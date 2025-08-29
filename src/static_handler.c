#include "../include/server.h"

// 发送静态文件
void http_send_static_file(client_t *client, const char *path) {
    if (!client || !path) {
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 安全检查：防止路径遍历攻击
    if (strstr(path, "..") || path[0] == '/') {
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 构建完整文件路径
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "static/%s", path);
    
    // 获取文件信息
    struct stat file_stat;
    if (stat(full_path, &file_stat) != 0) {
        log_message("文件不存在: %s", full_path);
        http_send_error(client, HTTP_404_NOT_FOUND);
        return;
    }
    
    // 检查是否为普通文件
    if (!S_ISREG(file_stat.st_mode)) {
        log_message("不是普通文件: %s", full_path);
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 检查文件大小
    if (file_stat.st_size > 10 * 1024 * 1024) { // 10MB限制
        log_message("文件过大: %s (%ld bytes)", full_path, file_stat.st_size);
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 打开文件
    FILE *file = fopen(full_path, "rb");
    if (!file) {
        log_message("无法打开文件: %s", full_path);
        http_send_error(client, HTTP_500_INTERNAL_ERROR);
        return;
    }
    
    // 读取文件内容
    char *file_content = malloc(file_stat.st_size + 1);
    if (!file_content) {
        log_message("内存分配失败");
        fclose(file);
        http_send_error(client, HTTP_500_INTERNAL_ERROR);
        return;
    }
    
    size_t bytes_read = fread(file_content, 1, file_stat.st_size, file);
    fclose(file);
    
    if (bytes_read != file_stat.st_size) {
        log_message("文件读取失败: %s", full_path);
        free(file_content);
        http_send_error(client, HTTP_500_INTERNAL_ERROR);
        return;
    }
    
    file_content[bytes_read] = '\0';
    
    // 获取MIME类型
    char *mime_type = get_mime_type(path);
    
    // 构建响应头
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %zu\r\n"
             "Connection: %s\r\n"
             "\r\n",
             mime_type,
             bytes_read,
             client->request.keep_alive ? "keep-alive" : "close");
    
    // 发送响应
    client->response.status = HTTP_200_OK;
    client->response.headers = strdup(headers);
    client->response.body = file_content;
    client->response.body_size = bytes_read;
    client->response.keep_alive = client->request.keep_alive;
    
    log_message("静态文件已发送: %s (%zu bytes)", path, bytes_read);
    http_send_response(client);
}

// 发送静态文件头信息（用于HEAD请求）
void http_send_static_file_head(client_t *client, const char *path) {
    if (!client || !path) {
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 安全检查：防止路径遍历攻击
    if (strstr(path, "..") || path[0] == '/') {
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 构建完整文件路径
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "static/%s", path);
    
    // 获取文件信息
    struct stat file_stat;
    if (stat(full_path, &file_stat) != 0) {
        log_message("文件不存在: %s", full_path);
        http_send_error(client, HTTP_404_NOT_FOUND);
        return;
    }
    
    // 检查是否为普通文件
    if (!S_ISREG(file_stat.st_mode)) {
        log_message("不是普通文件: %s", full_path);
        http_send_error(client, HTTP_400_BAD_REQUEST);
        return;
    }
    
    // 获取MIME类型
    char *mime_type = get_mime_type(path);
    
    // 构建响应头（不包含响应体）
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %ld\r\n"
             "Connection: %s\r\n"
             "\r\n",
             mime_type,
             file_stat.st_size,
             client->request.keep_alive ? "keep-alive" : "close");
    
    // 发送响应
    client->response.status = HTTP_200_OK;
    client->response.headers = strdup(headers);
    client->response.body = NULL;
    client->response.body_size = 0;
    client->response.keep_alive = client->request.keep_alive;
    
    log_message("静态文件头信息已发送: %s", path);
    http_send_response(client);
}

// 获取MIME类型
char* get_mime_type(const char *filename) {
    if (!filename) return "application/octet-stream";
    
    const char *ext = strrchr(filename, '.');
    if (!ext) return "application/octet-stream";
    
    ext++; // 跳过点号
    
    // 常见的MIME类型映射
    if (strcasecmp(ext, "html") == 0 || strcasecmp(ext, "htm") == 0) {
        return "text/html; charset=UTF-8";
    } else if (strcasecmp(ext, "css") == 0) {
        return "text/css";
    } else if (strcasecmp(ext, "js") == 0) {
        return "application/javascript";
    } else if (strcasecmp(ext, "json") == 0) {
        return "application/json";
    } else if (strcasecmp(ext, "xml") == 0) {
        return "application/xml";
    } else if (strcasecmp(ext, "txt") == 0) {
        return "text/plain; charset=UTF-8";
    } else if (strcasecmp(ext, "png") == 0) {
        return "image/png";
    } else if (strcasecmp(ext, "jpg") == 0 || strcasecmp(ext, "jpeg") == 0) {
        return "image/jpeg";
    } else if (strcasecmp(ext, "gif") == 0) {
        return "image/gif";
    } else if (strcasecmp(ext, "svg") == 0) {
        return "image/svg+xml";
    } else if (strcasecmp(ext, "ico") == 0) {
        return "image/x-icon";
    } else if (strcasecmp(ext, "pdf") == 0) {
        return "application/pdf";
    } else if (strcasecmp(ext, "zip") == 0) {
        return "application/zip";
    } else if (strcasecmp(ext, "tar") == 0) {
        return "application/x-tar";
    } else if (strcasecmp(ext, "gz") == 0) {
        return "application/gzip";
    } else {
        return "application/octet-stream";
    }
}

// 获取文件大小
int get_file_size(const char *path) {
    struct stat file_stat;
    if (stat(path, &file_stat) != 0) {
        return -1;
    }
    return (int)file_stat.st_size;
}
