#include "../include/server.h"

extern thread_pool_t *g_thread_pool;

// 设置非阻塞模式
void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

// 初始化服务器
int server_init(server_t *server, int port, int thread_count) {
    memset(server, 0, sizeof(server_t));
    server->port = port;
    server->thread_count = thread_count;
    server->state = SERVER_STOPPED;
    
    // 初始化互斥锁
    if (pthread_mutex_init(&server->clients_mutex, NULL) != 0) {
        log_message("初始化客户端互斥锁失败");
        return -1;
    }
    
    if (pthread_mutex_init(&server->epoll_mutex, NULL) != 0) {
        log_message("初始化epoll互斥锁失败");
        pthread_mutex_destroy(&server->clients_mutex);
        return -1;
    }
    
    // 分配客户端数组
    server->clients = calloc(MAX_CLIENTS, sizeof(client_t));
    if (!server->clients) {
        log_message("分配客户端数组失败");
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    // 创建监听socket
    server->listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->listen_fd == -1) {
        log_message("创建监听socket失败: %s", strerror(errno));
        free(server->clients);
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    // 设置socket选项
    int opt = 1;
    if (setsockopt(server->listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        log_message("设置socket选项失败: %s", strerror(errno));
        close(server->listen_fd);
        free(server->clients);
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    // 绑定地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server->listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_message("绑定地址失败: %s", strerror(errno));
        close(server->listen_fd);
        free(server->clients);
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    // 开始监听
    if (listen(server->listen_fd, SOMAXCONN) < 0) {
        log_message("开始监听失败: %s", strerror(errno));
        close(server->listen_fd);
        free(server->clients);
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    // 设置非阻塞模式
    set_nonblocking(server->listen_fd);
    
    // 初始化epoll
    if (epoll_init(server) != 0) {
        log_message("初始化epoll失败");
        close(server->listen_fd);
        free(server->clients);
        pthread_mutex_destroy(&server->clients_mutex);
        pthread_mutex_destroy(&server->epoll_mutex);
        return -1;
    }
    
    server->state = SERVER_RUNNING;
    log_message("服务器初始化成功");
    return 0;
}

// 启动服务器
int server_start(server_t *server) {
    if (server->state != SERVER_RUNNING) {
        log_message("服务器状态错误");
        return -1;
    }
    
    log_message("服务器开始运行，监听端口 %d", server->port);
    
    // 处理epoll事件
    epoll_handle_events(server);
    
    return 0;
}

// 停止服务器
void server_stop(server_t *server) {
    if (server->state == SERVER_STOPPED) {
        return;
    }
    
    log_message("正在停止服务器...");
    server->state = SERVER_STOPPING;
    
    // 关闭所有客户端连接
    pthread_mutex_lock(&server->clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (server->clients[i].fd > 0) {
            close(server->clients[i].fd);
            server->clients[i].fd = -1;
        }
    }
    pthread_mutex_unlock(&server->clients_mutex);
    
    // 关闭监听socket
    if (server->listen_fd > 0) {
        close(server->listen_fd);
        server->listen_fd = -1;
    }
    
    // 关闭epoll
    if (server->epoll_fd > 0) {
        close(server->epoll_fd);
        server->epoll_fd = -1;
    }
    
    server->state = SERVER_STOPPED;
    log_message("服务器已停止");
}

// 清理服务器资源
void server_cleanup(server_t *server) {
    if (server->clients) {
        free(server->clients);
        server->clients = NULL;
    }
    
    pthread_mutex_destroy(&server->clients_mutex);
    pthread_mutex_destroy(&server->epoll_mutex);
    
    log_message("服务器资源已清理");
}

// 添加客户端连接
int add_client(server_t *server, int client_fd, struct sockaddr_in *client_addr) {
    pthread_mutex_lock(&server->clients_mutex);
    
    // 查找空闲位置
    int index = -1;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (server->clients[i].fd == -1 || server->clients[i].fd == 0) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        log_message("客户端连接数已达上限");
        pthread_mutex_unlock(&server->clients_mutex);
        return -1;
    }
    
    // 初始化客户端结构
    memset(&server->clients[index], 0, sizeof(client_t));
    server->clients[index].fd = client_fd;
    server->clients[index].addr = *client_addr;
    server->clients[index].last_activity = time(NULL);
    server->clients[index].keep_alive = 1;
    
    server->client_count++;
    
    pthread_mutex_unlock(&server->clients_mutex);
    
    // 添加到epoll
    if (epoll_add_client(server, client_fd) != 0) {
        log_message("添加客户端到epoll失败");
        remove_client(server, index);
        return -1;
    }
    
    log_message("新客户端连接: %s:%d (fd: %d)", 
                inet_ntoa(client_addr->sin_addr), 
                ntohs(client_addr->sin_port), 
                client_fd);
    
    return index;
}

// 移除客户端连接
void remove_client(server_t *server, int index) {
    if (index < 0 || index >= MAX_CLIENTS) {
        return;
    }
    
    pthread_mutex_lock(&server->clients_mutex);
    
    if (server->clients[index].fd > 0) {
        log_message("客户端断开连接: %s:%d (fd: %d)", 
                    inet_ntoa(server->clients[index].addr.sin_addr),
                    ntohs(server->clients[index].addr.sin_port),
                    server->clients[index].fd);
        
        close(server->clients[index].fd);
        server->clients[index].fd = -1;
        server->client_count--;
        
        // 释放HTTP响应资源
        if (server->clients[index].response.headers) {
            free(server->clients[index].response.headers);
            server->clients[index].response.headers = NULL;
        }
        if (server->clients[index].response.body) {
            free(server->clients[index].response.body);
            server->clients[index].response.body = NULL;
        }
        if (server->clients[index].request.body) {
            free(server->clients[index].request.body);
            server->clients[index].request.body = NULL;
        }
    }
    
    pthread_mutex_unlock(&server->clients_mutex);
}
