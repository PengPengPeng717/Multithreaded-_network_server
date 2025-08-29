#include "../include/server.h"
#include <ctype.h>

// 字符串转小写
void str_tolower(char *str) {
    if (!str) return;
    
    for (int i = 0; str[i]; i++) {
        str[i] = tolower(str[i]);
    }
}

// 字符串转大写
void str_toupper(char *str) {
    if (!str) return;
    
    for (int i = 0; str[i]; i++) {
        str[i] = toupper(str[i]);
    }
}

// 去除字符串首尾空白字符
char* str_trim(char *str) {
    if (!str) return NULL;
    
    // 去除首部空白
    while (*str && isspace(*str)) {
        str++;
    }
    
    if (*str == '\0') {
        return str;
    }
    
    // 去除尾部空白
    char *end = str + strlen(str) - 1;
    while (end > str && isspace(*end)) {
        end--;
    }
    
    *(end + 1) = '\0';
    return str;
}

// 安全的字符串复制
char* safe_strcpy(char *dest, const char *src, size_t dest_size) {
    if (!dest || !src || dest_size == 0) {
        return NULL;
    }
    
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
    return dest;
}

// 安全的字符串连接
char* safe_strcat(char *dest, const char *src, size_t dest_size) {
    if (!dest || !src || dest_size == 0) {
        return NULL;
    }
    
    size_t dest_len = strlen(dest);
    if (dest_len >= dest_size - 1) {
        return dest; // 目标字符串已满
    }
    
    strncat(dest, src, dest_size - dest_len - 1);
    return dest;
}

// 检查字符串是否为空或只包含空白字符
int is_empty_or_whitespace(const char *str) {
    if (!str) return 1;
    
    while (*str) {
        if (!isspace(*str)) {
            return 0;
        }
        str++;
    }
    return 1;
}

// 获取当前时间戳（毫秒）
long long get_timestamp_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// 格式化时间字符串
void format_time(char *buffer, size_t buffer_size, time_t timestamp) {
    struct tm *tm_info = localtime(&timestamp);
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", tm_info);
}

// 检查文件是否存在
int file_exists(const char *path) {
    if (!path) return 0;
    
    struct stat file_stat;
    return (stat(path, &file_stat) == 0);
}

// 检查是否为目录
int is_directory(const char *path) {
    if (!path) return 0;
    
    struct stat file_stat;
    if (stat(path, &file_stat) != 0) {
        return 0;
    }
    return S_ISDIR(file_stat.st_mode);
}

// 创建目录（如果不存在）
int create_directory(const char *path) {
    if (!path) return -1;
    
    // 检查目录是否已存在
    if (is_directory(path)) {
        return 0;
    }
    
    // 创建目录
    return mkdir(path, 0755);
}

// 获取文件扩展名
const char* get_file_extension(const char *filename) {
    if (!filename) return NULL;
    
    const char *ext = strrchr(filename, '.');
    if (!ext || ext == filename) {
        return NULL;
    }
    
    return ext + 1;
}

// 检查字符串是否以指定前缀开头
int starts_with(const char *str, const char *prefix) {
    if (!str || !prefix) return 0;
    
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

// 检查字符串是否以指定后缀结尾
int ends_with(const char *str, const char *suffix) {
    if (!str || !suffix) return 0;
    
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    
    if (suffix_len > str_len) return 0;
    
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

// 分割字符串
char** split_string(const char *str, const char *delimiter, int *count) {
    if (!str || !delimiter || !count) return NULL;
    
    *count = 0;
    
    // 计算分割后的字符串数量
    char *str_copy = strdup(str);
    if (!str_copy) return NULL;
    
    char *token = strtok(str_copy, delimiter);
    while (token) {
        (*count)++;
        token = strtok(NULL, delimiter);
    }
    
    free(str_copy);
    
    if (*count == 0) return NULL;
    
    // 分配字符串数组
    char **result = malloc(sizeof(char*) * (*count));
    if (!result) return NULL;
    
    // 重新分割字符串
    str_copy = strdup(str);
    if (!str_copy) {
        free(result);
        return NULL;
    }
    
    int i = 0;
    token = strtok(str_copy, delimiter);
    while (token && i < *count) {
        result[i] = strdup(token);
        if (!result[i]) {
            // 清理已分配的内存
            for (int j = 0; j < i; j++) {
                free(result[j]);
            }
            free(result);
            free(str_copy);
            return NULL;
        }
        i++;
        token = strtok(NULL, delimiter);
    }
    
    free(str_copy);
    return result;
}

// 释放分割字符串的结果
void free_split_string(char **strings, int count) {
    if (!strings) return;
    
    for (int i = 0; i < count; i++) {
        if (strings[i]) {
            free(strings[i]);
        }
    }
    free(strings);
}

// 生成随机字符串
void generate_random_string(char *buffer, size_t length) {
    if (!buffer || length == 0) return;
    
    const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    size_t charset_size = strlen(charset);
    
    for (size_t i = 0; i < length - 1; i++) {
        int key = rand() % charset_size;
        buffer[i] = charset[key];
    }
    buffer[length - 1] = '\0';
}

// 计算字符串的哈希值
unsigned int hash_string(const char *str) {
    if (!str) return 0;
    
    unsigned int hash = 5381;
    int c;
    
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    
    return hash;
}
