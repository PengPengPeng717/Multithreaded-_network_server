#include "../include/server.h"
#include <ctype.h>

// 解析HTTP请求
int http_parse_request(client_t *client) {
    if (!client || client->buffer_size == 0) {
        return -1;
    }
    
    // 确保缓冲区以null结尾
    client->buffer[client->buffer_size] = '\0';
    
    // 查找请求行的结束位置
    char *end_of_line = strstr(client->buffer, "\r\n");
    if (!end_of_line) {
        return -1; // 请求行不完整
    }
    
    // 解析请求行
    char *request_line = client->buffer;
    *end_of_line = '\0';
    
    // 分割请求行: METHOD URL VERSION
    char *method_str = strtok(request_line, " ");
    char *url_str = strtok(NULL, " ");
    char *version_str = strtok(NULL, " ");
    
    if (!method_str || !url_str || !version_str) {
        log_message("HTTP请求行格式错误");
        return -1;
    }
    
    // 解析HTTP方法
    if (strcmp(method_str, "GET") == 0) {
        client->request.method = HTTP_GET;
    } else if (strcmp(method_str, "POST") == 0) {
        client->request.method = HTTP_POST;
    } else if (strcmp(method_str, "HEAD") == 0) {
        client->request.method = HTTP_HEAD;
    } else {
        client->request.method = HTTP_UNKNOWN;
        log_message("不支持的HTTP方法: %s", method_str);
        return -1;
    }
    
    // 复制URL
    strncpy(client->request.url, url_str, MAX_URL_SIZE - 1);
    client->request.url[MAX_URL_SIZE - 1] = '\0';
    
    // 检查HTTP版本
    if (strncmp(version_str, "HTTP/1.", 7) != 0) {
        log_message("不支持的HTTP版本: %s", version_str);
        return -1;
    }
    
    // 解析请求头
    char *headers_start = end_of_line + 2;
    char *headers_end = strstr(headers_start, "\r\n\r\n");
    
    if (!headers_end) {
        return -1; // 请求头不完整
    }
    
    // 复制请求头
    size_t headers_len = headers_end - headers_start;
    if (headers_len >= MAX_HEADER_SIZE) {
        log_message("请求头过大");
        return -1;
    }
    
    strncpy(client->request.headers, headers_start, headers_len);
    client->request.headers[headers_len] = '\0';
    
    // 解析Connection头
    client->request.keep_alive = 0;
    char *connection_header = strcasestr(client->request.headers, "connection:");
    if (connection_header) {
        connection_header += 11; // 跳过"connection:"
        while (*connection_header == ' ' || *connection_header == '\t') {
            connection_header++;
        }
        if (strncasecmp(connection_header, "keep-alive", 10) == 0) {
            client->request.keep_alive = 1;
        }
    } else {
        // 默认HTTP/1.1使用keep-alive
        if (strstr(version_str, "HTTP/1.1")) {
            client->request.keep_alive = 1;
        }
    }
    
    // 解析Content-Length头
    client->request.body_size = 0;
    char *content_length_header = strcasestr(client->request.headers, "content-length:");
    if (content_length_header) {
        content_length_header += 15; // 跳过"content-length:"
        while (*content_length_header == ' ' || *content_length_header == '\t') {
            content_length_header++;
        }
        client->request.body_size = atoi(content_length_header);
    }
    
    // 处理请求体
    char *body_start = headers_end + 4;
    size_t body_len = client->buffer_size - (body_start - client->buffer);
    
    if (client->request.body_size > 0 && body_len > 0) {
        if (body_len >= client->request.body_size) {
            // 请求体完整
            client->request.body = malloc(client->request.body_size + 1);
            if (client->request.body) {
                memcpy(client->request.body, body_start, client->request.body_size);
                client->request.body[client->request.body_size] = '\0';
            }
        } else {
            // 请求体不完整，等待更多数据
            return -1;
        }
    }
    
    log_message("HTTP请求解析完成: %s %s", method_str, url_str);
    return 0;
}

// 解析URL参数
void parse_url_params(const char *url, char *path, char *query) {
    if (!url) return;
    
    const char *query_start = strchr(url, '?');
    if (query_start) {
        // 有查询参数
        size_t path_len = query_start - url;
        strncpy(path, url, path_len);
        path[path_len] = '\0';
        strcpy(query, query_start + 1);
    } else {
        // 没有查询参数
        strcpy(path, url);
        query[0] = '\0';
    }
}

// 解析查询参数
char* get_query_param(const char *query, const char *param_name) {
    if (!query || !param_name) return NULL;
    
    char *query_copy = strdup(query);
    if (!query_copy) return NULL;
    
    char *token = strtok(query_copy, "&");
    while (token) {
        char *equal_sign = strchr(token, '=');
        if (equal_sign) {
            *equal_sign = '\0';
            if (strcmp(token, param_name) == 0) {
                char *value = strdup(equal_sign + 1);
                free(query_copy);
                return value;
            }
        }
        token = strtok(NULL, "&");
    }
    
    free(query_copy);
    return NULL;
}

// URL解码
void url_decode(char *str) {
    if (!str) return;
    
    char *src = str;
    char *dst = str;
    
    while (*src) {
        if (*src == '%' && isxdigit(src[1]) && isxdigit(src[2])) {
            char hex[3] = {src[1], src[2], '\0'};
            *dst = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            *dst = ' ';
            src++;
        } else {
            *dst = *src;
            src++;
        }
        dst++;
    }
    *dst = '\0';
}

// 获取请求头值
char* get_header_value(const char *headers, const char *header_name) {
    if (!headers || !header_name) return NULL;
    
    char *header_start = strcasestr(headers, header_name);
    if (!header_start) return NULL;
    
    // 确保这是完整的头部字段
    if (header_start != headers) {
        char prev_char = *(header_start - 1);
        if (prev_char != '\n' && prev_char != '\r') {
            return NULL;
        }
    }
    
    header_start += strlen(header_name);
    
    // 跳过冒号和空白字符
    while (*header_start == ':' || *header_start == ' ' || *header_start == '\t') {
        header_start++;
    }
    
    // 找到行结束
    char *line_end = strchr(header_start, '\r');
    if (!line_end) {
        line_end = strchr(header_start, '\n');
    }
    
    if (!line_end) return NULL;
    
    // 计算值的长度
    size_t value_len = line_end - header_start;
    char *value = malloc(value_len + 1);
    if (!value) return NULL;
    
    strncpy(value, header_start, value_len);
    value[value_len] = '\0';
    
    return value;
}
