#ifndef SERVER_H
#define SERVER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>

// 服务器配置
#define MAX_EVENTS 1024
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 10000
#define DEFAULT_PORT 8080
#define DEFAULT_THREADS 4
#define KEEP_ALIVE_TIMEOUT 60

// HTTP相关常量
#define MAX_HEADER_SIZE 8192
#define MAX_URL_SIZE 2048
#define MAX_METHOD_SIZE 16

// 服务器状态
typedef enum {
    SERVER_RUNNING,
    SERVER_STOPPING,
    SERVER_STOPPED
} server_state_t;

// HTTP请求方法
typedef enum {
    HTTP_GET,
    HTTP_POST,
    HTTP_HEAD,
    HTTP_UNKNOWN
} http_method_t;

// HTTP响应状态码
typedef enum {
    HTTP_200_OK = 200,
    HTTP_400_BAD_REQUEST = 400,
    HTTP_404_NOT_FOUND = 404,
    HTTP_500_INTERNAL_ERROR = 500
} http_status_t;

// HTTP请求结构
typedef struct {
    http_method_t method;
    char url[MAX_URL_SIZE];
    char headers[MAX_HEADER_SIZE];
    char *body;
    size_t body_size;
    int keep_alive;
} http_request_t;

// HTTP响应结构
typedef struct {
    http_status_t status;
    char *headers;
    char *body;
    size_t body_size;
    int keep_alive;
} http_response_t;

// 客户端连接结构
typedef struct {
    int fd;
    struct sockaddr_in addr;
    time_t last_activity;
    http_request_t request;
    http_response_t response;
    char buffer[BUFFER_SIZE];
    size_t buffer_size;
    int keep_alive;
} client_t;

// 服务器结构
typedef struct {
    int listen_fd;
    int epoll_fd;
    int port;
    int thread_count;
    server_state_t state;
    pthread_t *worker_threads;
    client_t *clients;
    int client_count;
    pthread_mutex_t clients_mutex;
    pthread_mutex_t epoll_mutex;
} server_t;

// 线程池任务结构
typedef struct {
    void (*handler)(client_t *client);
    client_t *client;
} task_t;

// 线程池结构
typedef struct {
    pthread_t *threads;
    int thread_count;
    task_t *task_queue;
    int queue_size;
    int queue_head;
    int queue_tail;
    int task_count;
    pthread_mutex_t queue_mutex;
    pthread_cond_t queue_cond;
    int shutdown;
} thread_pool_t;

// 服务器核心函数
int server_init(server_t *server, int port, int thread_count);
int server_start(server_t *server);
void server_stop(server_t *server);
void server_cleanup(server_t *server);

// epoll处理函数
int epoll_init(server_t *server);
int epoll_add_client(server_t *server, int client_fd);
int epoll_remove_client(server_t *server, int client_fd);
void epoll_handle_events(server_t *server);

// 线程池函数
thread_pool_t* thread_pool_create(int thread_count);
void thread_pool_destroy(thread_pool_t *pool);
int thread_pool_add_task(thread_pool_t *pool, void (*handler)(client_t *), client_t *client);
void* thread_pool_worker(void *arg);

// HTTP处理函数
void http_handle_request(client_t *client);
int http_parse_request(client_t *client);
void http_send_response(client_t *client);
void http_send_error(client_t *client, http_status_t status);
void http_send_static_file(client_t *client, const char *path);

// 工具函数
void set_nonblocking(int fd);
void log_message(const char *format, ...);
void signal_handler(int sig);
int get_file_size(const char *path);
char* get_mime_type(const char *filename);

// 客户端管理函数
int add_client(server_t *server, int client_fd, struct sockaddr_in *client_addr);
void remove_client(server_t *server, int index);

// HTTP处理函数声明
void handle_get_request(client_t *client, const char *path, const char *query);
void handle_post_request(client_t *client, const char *path, const char *query);
void handle_head_request(client_t *client, const char *path, const char *query);
void handle_api_request(client_t *client, const char *api_path, const char *query);
void send_welcome_page(client_t *client);
void send_status_api(client_t *client);
void send_echo_api(client_t *client, const char *query);
void http_send_static_file_head(client_t *client, const char *path);

// epoll处理函数声明
void handle_new_connection(server_t *server);
void handle_client_data(server_t *server, int fd, uint32_t events);
void check_timeout_connections(server_t *server);

// HTTP解析函数声明
void parse_url_params(const char *url, char *path, char *query);
char* get_query_param(const char *query, const char *param_name);
void url_decode(char *str);
char* get_header_value(const char *headers, const char *header_name);

// 全局变量声明
extern server_t g_server;
extern thread_pool_t *g_thread_pool;

#endif // SERVER_H
