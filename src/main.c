#include "../include/server.h"
#include <stdarg.h>

// 全局变量
server_t g_server;
thread_pool_t *g_thread_pool;

// 日志函数实现
void log_message(const char *format, ...) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_str[26];
    strftime(time_str, 26, "%Y-%m-%d %H:%M:%S", tm_info);
    
    printf("[%s] ", time_str);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
    fflush(stdout);
}

// 信号处理函数
void signal_handler(int sig) {
    log_message("收到信号 %d，正在关闭服务器...", sig);
    server_stop(&g_server);
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    int thread_count = DEFAULT_THREADS;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port = atoi(argv[i + 1]);
            i++;
        } else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            thread_count = atoi(argv[i + 1]);
            i++;
        } else if (strcmp(argv[i], "-h") == 0) {
            printf("用法: %s [-p port] [-t threads]\n", argv[0]);
            printf("  -p port    服务器端口 (默认: %d)\n", DEFAULT_PORT);
            printf("  -t threads 工作线程数 (默认: %d)\n", DEFAULT_THREADS);
            printf("  -h         显示此帮助信息\n");
            return 0;
        }
    }
    
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    log_message("启动多线程网络服务器...");
    log_message("端口: %d, 线程数: %d", port, thread_count);
    
    // 初始化服务器
    if (server_init(&g_server, port, thread_count) != 0) {
        log_message("服务器初始化失败");
        return 1;
    }
    
    // 创建线程池
    g_thread_pool = thread_pool_create(thread_count);
    if (!g_thread_pool) {
        log_message("线程池创建失败");
        server_cleanup(&g_server);
        return 1;
    }
    
    log_message("服务器初始化完成，开始监听...");
    
    // 启动服务器
    if (server_start(&g_server) != 0) {
        log_message("服务器启动失败");
        thread_pool_destroy(g_thread_pool);
        server_cleanup(&g_server);
        return 1;
    }
    
    // 清理资源
    thread_pool_destroy(g_thread_pool);
    server_cleanup(&g_server);
    
    log_message("服务器已关闭");
    return 0;
}
