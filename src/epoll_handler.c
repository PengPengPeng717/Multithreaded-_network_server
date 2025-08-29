#include "../include/server.h"

extern thread_pool_t *g_thread_pool;

// 初始化epoll
int epoll_init(server_t *server) {
    server->epoll_fd = epoll_create1(0);
    if (server->epoll_fd == -1) {
        log_message("创建epoll实例失败: %s", strerror(errno));
        return -1;
    }
    
    // 添加监听socket到epoll
    struct epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN;
    event.data.fd = server->listen_fd;
    
    if (epoll_ctl(server->epoll_fd, EPOLL_CTL_ADD, server->listen_fd, &event) == -1) {
        log_message("添加监听socket到epoll失败: %s", strerror(errno));
        close(server->epoll_fd);
        return -1;
    }
    
    log_message("epoll初始化成功");
    return 0;
}

// 添加客户端到epoll
int epoll_add_client(server_t *server, int client_fd) {
    struct epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN | EPOLLET; // 边缘触发模式
    event.data.fd = client_fd;
    
    pthread_mutex_lock(&server->epoll_mutex);
    int result = epoll_ctl(server->epoll_fd, EPOLL_CTL_ADD, client_fd, &event);
    pthread_mutex_unlock(&server->epoll_mutex);
    
    if (result == -1) {
        log_message("添加客户端到epoll失败: %s", strerror(errno));
        return -1;
    }
    
    return 0;
}

// 从epoll移除客户端
int epoll_remove_client(server_t *server, int client_fd) {
    pthread_mutex_lock(&server->epoll_mutex);
    int result = epoll_ctl(server->epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
    pthread_mutex_unlock(&server->epoll_mutex);
    
    if (result == -1 && errno != ENOENT) {
        log_message("从epoll移除客户端失败: %s", strerror(errno));
        return -1;
    }
    
    return 0;
}

// 处理epoll事件
void epoll_handle_events(server_t *server) {
    struct epoll_event events[MAX_EVENTS];
    
    while (server->state == SERVER_RUNNING) {
        int nfds = epoll_wait(server->epoll_fd, events, MAX_EVENTS, 1000); // 1秒超时
        
        if (nfds == -1) {
            if (errno == EINTR) {
                continue; // 被信号中断，继续
            }
            log_message("epoll_wait失败: %s", strerror(errno));
            break;
        }
        
        for (int i = 0; i < nfds; i++) {
            int fd = events[i].data.fd;
            
            if (fd == server->listen_fd) {
                // 处理新连接
                handle_new_connection(server);
            } else {
                // 处理客户端数据
                handle_client_data(server, fd, events[i].events);
            }
        }
        
        // 检查超时连接
        check_timeout_connections(server);
    }
}

// 处理新连接
void handle_new_connection(server_t *server) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    while (1) {
        int client_fd = accept(server->listen_fd, (struct sockaddr*)&client_addr, &addr_len);
        if (client_fd == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 没有更多连接
                break;
            }
            log_message("接受连接失败: %s", strerror(errno));
            break;
        }
        
        // 设置非阻塞模式
        set_nonblocking(client_fd);
        
        // 添加到客户端列表
        int client_index = add_client(server, client_fd, &client_addr);
        if (client_index == -1) {
            close(client_fd);
            continue;
        }
    }
}

// 处理客户端数据
void handle_client_data(server_t *server, int fd, uint32_t events) {
    // 查找客户端索引
    int client_index = -1;
    pthread_mutex_lock(&server->clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (server->clients[i].fd == fd) {
            client_index = i;
            break;
        }
    }
    pthread_mutex_unlock(&server->clients_mutex);
    
    if (client_index == -1) {
        log_message("未找到客户端 fd: %d", fd);
        return;
    }
    
    client_t *client = &server->clients[client_index];
    
    if (events & EPOLLIN) {
        // 读取数据
        ssize_t bytes_read = read(fd, client->buffer + client->buffer_size, 
                                 BUFFER_SIZE - client->buffer_size);
        
        if (bytes_read > 0) {
            client->buffer_size += bytes_read;
            client->last_activity = time(NULL);
            
            // 尝试解析HTTP请求
            if (http_parse_request(client) == 0) {
                // 请求解析完成，添加到线程池处理
                if (thread_pool_add_task(g_thread_pool, http_handle_request, client) != 0) {
                    log_message("添加任务到线程池失败");
                    http_send_error(client, HTTP_500_INTERNAL_ERROR);
                }
            }
        } else if (bytes_read == 0) {
            // 客户端关闭连接
            log_message("客户端关闭连接: fd %d", fd);
            epoll_remove_client(server, fd);
            remove_client(server, client_index);
        } else {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                log_message("读取客户端数据失败: %s", strerror(errno));
                epoll_remove_client(server, fd);
                remove_client(server, client_index);
            }
        }
    }
    
    if (events & EPOLLOUT) {
        // 发送数据
        if (client->response.headers || client->response.body) {
            http_send_response(client);
        }
    }
    
    if (events & (EPOLLERR | EPOLLHUP)) {
        // 连接错误或挂起
        log_message("客户端连接错误: fd %d", fd);
        epoll_remove_client(server, fd);
        remove_client(server, client_index);
    }
}

// 检查超时连接
void check_timeout_connections(server_t *server) {
    time_t now = time(NULL);
    
    pthread_mutex_lock(&server->clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (server->clients[i].fd > 0) {
            if (now - server->clients[i].last_activity > KEEP_ALIVE_TIMEOUT) {
                log_message("客户端连接超时: fd %d", server->clients[i].fd);
                epoll_remove_client(server, server->clients[i].fd);
                remove_client(server, i);
            }
        }
    }
    pthread_mutex_unlock(&server->clients_mutex);
}
