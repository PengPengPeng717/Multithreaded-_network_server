#include "../include/server.h"

extern server_t g_server;

// 处理HTTP请求
void http_handle_request(client_t *client) {
    if (!client) return;
    
    log_message("处理HTTP请求: %s %s", 
                client->request.method == HTTP_GET ? "GET" : 
                client->request.method == HTTP_POST ? "POST" : 
                client->request.method == HTTP_HEAD ? "HEAD" : "UNKNOWN",
                client->request.url);
    
    // 解析URL路径和查询参数
    char path[MAX_URL_SIZE];
    char query[MAX_URL_SIZE];
    parse_url_params(client->request.url, path, query);
    
    // URL解码
    url_decode(path);
    
    // 根据HTTP方法处理请求
    switch (client->request.method) {
        case HTTP_GET:
            handle_get_request(client, path, query);
            break;
        case HTTP_POST:
            handle_post_request(client, path, query);
            break;
        case HTTP_HEAD:
            handle_head_request(client, path, query);
            break;
        default:
            http_send_error(client, HTTP_400_BAD_REQUEST);
            break;
    }
}

// 处理GET请求
void handle_get_request(client_t *client, const char *path, const char *query) {
    if (strcmp(path, "/") == 0) {
        // 根路径，返回欢迎页面
        send_welcome_page(client);
    } else if (strncmp(path, "/static/", 8) == 0) {
        // 静态文件请求
        http_send_static_file(client, path + 8); // 跳过"/static/"
    } else if (strncmp(path, "/api/", 5) == 0) {
        // API请求
        handle_api_request(client, path + 5, query);
    } else {
        // 404 Not Found
        http_send_error(client, HTTP_404_NOT_FOUND);
    }
}

// 处理POST请求
void handle_post_request(client_t *client, const char *path, const char *query) {
    if (strncmp(path, "/api/", 5) == 0) {
        // API请求
        handle_api_request(client, path + 5, query);
    } else {
        // 405 Method Not Allowed
        http_send_error(client, HTTP_400_BAD_REQUEST);
    }
}

// 处理HEAD请求
void handle_head_request(client_t *client, const char *path, const char *query) {
    // HEAD请求与GET类似，但不返回响应体
    if (strncmp(path, "/static/", 8) == 0) {
        // 静态文件请求
        http_send_static_file_head(client, path + 8);
    } else {
        http_send_error(client, HTTP_404_NOT_FOUND);
    }
}

// 处理API请求
void handle_api_request(client_t *client, const char *api_path, const char *query) {
    if (strcmp(api_path, "status") == 0) {
        // 服务器状态API
        send_status_api(client);
    } else if (strcmp(api_path, "echo") == 0) {
        // 回显API
        send_echo_api(client, query);
    } else {
        http_send_error(client, HTTP_404_NOT_FOUND);
    }
}

// 发送欢迎页面
void send_welcome_page(client_t *client) {
    const char *html = "<!DOCTYPE html>\n"
                      "<html>\n"
                      "<head>\n"
                      "    <title>多线程网络服务器</title>\n"
                      "    <meta charset=\"UTF-8\">\n"
                      "    <style>\n"
                      "        body { font-family: Arial, sans-serif; margin: 40px; }\n"
                      "        .container { max-width: 800px; margin: 0 auto; }\n"
                      "        h1 { color: #333; }\n"
                      "        .api-section { margin: 20px 0; padding: 15px; background: #f5f5f5; }\n"
                      "        code { background: #e0e0e0; padding: 2px 4px; }\n"
                      "    </style>\n"
                      "</head>\n"
                      "<body>\n"
                      "    <div class=\"container\">\n"
                      "        <h1>欢迎使用多线程网络服务器</h1>\n"
                      "        <p>这是一个基于C语言和epoll的高性能网络服务器框架。</p>\n"
                      "        \n"
                      "        <div class=\"api-section\">\n"
                      "            <h2>API接口</h2>\n"
                      "            <p><strong>GET /api/status</strong> - 获取服务器状态</p>\n"
                      "            <p><strong>GET /api/echo?msg=hello</strong> - 回显消息</p>\n"
                      "        </div>\n"
                      "        \n"
                      "        <div class=\"api-section\">\n"
                      "            <h2>静态文件</h2>\n"
                      "            <p>静态文件通过 <code>/static/</code> 路径访问</p>\n"
                      "        </div>\n"
                      "    </div>\n"
                      "</body>\n"
                      "</html>";
    
    // 构建响应头
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: text/html; charset=UTF-8\r\n"
             "Content-Length: %zu\r\n"
             "Connection: %s\r\n"
             "\r\n",
             strlen(html),
             client->request.keep_alive ? "keep-alive" : "close");
    
    // 发送响应
    client->response.status = HTTP_200_OK;
    client->response.headers = strdup(headers);
    client->response.body = strdup(html);
    client->response.body_size = strlen(html);
    client->response.keep_alive = client->request.keep_alive;
    
    http_send_response(client);
}

// 发送状态API
void send_status_api(client_t *client) {
    int active_threads, queue_size;
    thread_pool_get_stats(g_thread_pool, &active_threads, &queue_size);
    
    char json[1024];
    snprintf(json, sizeof(json),
             "{\n"
             "    \"status\": \"running\",\n"
             "    \"server\": {\n"
             "        \"port\": %d,\n"
             "        \"clients\": %d,\n"
             "        \"max_clients\": %d\n"
             "    },\n"
             "    \"thread_pool\": {\n"
             "        \"active_threads\": %d,\n"
             "        \"queue_size\": %d\n"
             "    },\n"
             "    \"timestamp\": %ld\n"
             "}",
             g_server.port,
             g_server.client_count,
             MAX_CLIENTS,
             active_threads,
             queue_size,
             time(NULL));
    
    // 构建响应头
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: application/json; charset=UTF-8\r\n"
             "Content-Length: %zu\r\n"
             "Connection: %s\r\n"
             "\r\n",
             strlen(json),
             client->request.keep_alive ? "keep-alive" : "close");
    
    // 发送响应
    client->response.status = HTTP_200_OK;
    client->response.headers = strdup(headers);
    client->response.body = strdup(json);
    client->response.body_size = strlen(json);
    client->response.keep_alive = client->request.keep_alive;
    
    http_send_response(client);
}

// 发送回显API
void send_echo_api(client_t *client, const char *query) {
    char *msg = get_query_param(query, "msg");
    if (!msg) {
        msg = strdup("Hello, World!");
    }
    
    char json[1024];
    snprintf(json, sizeof(json),
             "{\n"
             "    \"message\": \"%s\",\n"
             "    \"timestamp\": %ld\n"
             "}",
             msg,
             time(NULL));
    
    // 构建响应头
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: application/json; charset=UTF-8\r\n"
             "Content-Length: %zu\r\n"
             "Connection: %s\r\n"
             "\r\n",
             strlen(json),
             client->request.keep_alive ? "keep-alive" : "close");
    
    // 发送响应
    client->response.status = HTTP_200_OK;
    client->response.headers = strdup(headers);
    client->response.body = strdup(json);
    client->response.body_size = strlen(json);
    client->response.keep_alive = client->request.keep_alive;
    
    free(msg);
    http_send_response(client);
}

// 发送HTTP响应
void http_send_response(client_t *client) {
    if (!client || !client->response.headers) {
        return;
    }
    
    // 发送响应头
    ssize_t sent = send(client->fd, client->response.headers, strlen(client->response.headers), 0);
    if (sent < 0) {
        log_message("发送响应头失败: %s", strerror(errno));
        return;
    }
    
    // 发送响应体
    if (client->response.body && client->response.body_size > 0) {
        sent = send(client->fd, client->response.body, client->response.body_size, 0);
        if (sent < 0) {
            log_message("发送响应体失败: %s", strerror(errno));
            return;
        }
    }
    
    log_message("HTTP响应已发送: %d", client->response.status);
    
    // 清理响应资源
    if (client->response.headers) {
        free(client->response.headers);
        client->response.headers = NULL;
    }
    if (client->response.body) {
        free(client->response.body);
        client->response.body = NULL;
    }
    
    // 如果不是keep-alive连接，关闭连接
    if (!client->response.keep_alive) {
        close(client->fd);
        client->fd = -1;
    }
}

// 发送HTTP错误响应
void http_send_error(client_t *client, http_status_t status) {
    const char *status_text = "";
    const char *error_html = "";
    
    switch (status) {
        case HTTP_400_BAD_REQUEST:
            status_text = "Bad Request";
            error_html = "<h1>400 Bad Request</h1><p>请求格式错误</p>";
            break;
        case HTTP_404_NOT_FOUND:
            status_text = "Not Found";
            error_html = "<h1>404 Not Found</h1><p>请求的资源不存在</p>";
            break;
        case HTTP_500_INTERNAL_ERROR:
            status_text = "Internal Server Error";
            error_html = "<h1>500 Internal Server Error</h1><p>服务器内部错误</p>";
            break;
        default:
            status_text = "Unknown Error";
            error_html = "<h1>未知错误</h1>";
            break;
    }
    
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 %d %s\r\n"
             "Content-Type: text/html; charset=UTF-8\r\n"
             "Content-Length: %zu\r\n"
             "Connection: %s\r\n"
             "\r\n",
             status, status_text,
             strlen(error_html),
             client->request.keep_alive ? "keep-alive" : "close");
    
    client->response.status = status;
    client->response.headers = strdup(headers);
    client->response.body = strdup(error_html);
    client->response.body_size = strlen(error_html);
    client->response.keep_alive = client->request.keep_alive;
    
    http_send_response(client);
}
