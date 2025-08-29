#include "../include/server.h"

// 创建线程池
thread_pool_t* thread_pool_create(int thread_count) {
    if (thread_count <= 0) {
        log_message("线程数必须大于0");
        return NULL;
    }
    
    thread_pool_t *pool = malloc(sizeof(thread_pool_t));
    if (!pool) {
        log_message("分配线程池内存失败");
        return NULL;
    }
    
    // 初始化线程池结构
    pool->thread_count = thread_count;
    pool->queue_size = thread_count * 2; // 队列大小为线程数的2倍
    pool->queue_head = 0;
    pool->queue_tail = 0;
    pool->task_count = 0;
    pool->shutdown = 0;
    
    // 分配线程数组
    pool->threads = malloc(sizeof(pthread_t) * thread_count);
    if (!pool->threads) {
        log_message("分配线程数组失败");
        free(pool);
        return NULL;
    }
    
    // 分配任务队列
    pool->task_queue = malloc(sizeof(task_t) * pool->queue_size);
    if (!pool->task_queue) {
        log_message("分配任务队列失败");
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 初始化互斥锁和条件变量
    if (pthread_mutex_init(&pool->queue_mutex, NULL) != 0) {
        log_message("初始化队列互斥锁失败");
        free(pool->task_queue);
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    if (pthread_cond_init(&pool->queue_cond, NULL) != 0) {
        log_message("初始化队列条件变量失败");
        pthread_mutex_destroy(&pool->queue_mutex);
        free(pool->task_queue);
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 创建工作线程
    for (int i = 0; i < thread_count; i++) {
        if (pthread_create(&pool->threads[i], NULL, thread_pool_worker, pool) != 0) {
            log_message("创建工作线程失败");
            thread_pool_destroy(pool);
            return NULL;
        }
    }
    
    log_message("线程池创建成功，线程数: %d", thread_count);
    return pool;
}

// 销毁线程池
void thread_pool_destroy(thread_pool_t *pool) {
    if (!pool) {
        return;
    }
    
    // 设置关闭标志
    pthread_mutex_lock(&pool->queue_mutex);
    pool->shutdown = 1;
    pthread_mutex_unlock(&pool->queue_mutex);
    
    // 唤醒所有等待的线程
    pthread_cond_broadcast(&pool->queue_cond);
    
    // 等待所有线程结束
    for (int i = 0; i < pool->thread_count; i++) {
        pthread_join(pool->threads[i], NULL);
    }
    
    // 清理资源
    pthread_mutex_destroy(&pool->queue_mutex);
    pthread_cond_destroy(&pool->queue_cond);
    
    if (pool->task_queue) {
        free(pool->task_queue);
    }
    if (pool->threads) {
        free(pool->threads);
    }
    
    free(pool);
    log_message("线程池已销毁");
}

// 添加任务到线程池
int thread_pool_add_task(thread_pool_t *pool, void (*handler)(client_t *), client_t *client) {
    if (!pool || !handler || !client) {
        return -1;
    }
    
    pthread_mutex_lock(&pool->queue_mutex);
    
    // 检查是否已关闭
    if (pool->shutdown) {
        pthread_mutex_unlock(&pool->queue_mutex);
        return -1;
    }
    
    // 检查队列是否已满
    if (pool->task_count >= pool->queue_size) {
        pthread_mutex_unlock(&pool->queue_mutex);
        log_message("任务队列已满");
        return -1;
    }
    
    // 添加任务到队列
    pool->task_queue[pool->queue_tail].handler = handler;
    pool->task_queue[pool->queue_tail].client = client;
    pool->queue_tail = (pool->queue_tail + 1) % pool->queue_size;
    pool->task_count++;
    
    pthread_mutex_unlock(&pool->queue_mutex);
    
    // 唤醒一个等待的线程
    pthread_cond_signal(&pool->queue_cond);
    
    return 0;
}

// 工作线程函数
void* thread_pool_worker(void *arg) {
    thread_pool_t *pool = (thread_pool_t*)arg;
    
    while (1) {
        task_t task;
        int got_task = 0;
        
        pthread_mutex_lock(&pool->queue_mutex);
        
        // 等待任务或关闭信号
        while (pool->task_count == 0 && !pool->shutdown) {
            pthread_cond_wait(&pool->queue_cond, &pool->queue_mutex);
        }
        
        // 检查是否应该退出
        if (pool->shutdown && pool->task_count == 0) {
            pthread_mutex_unlock(&pool->queue_mutex);
            pthread_exit(NULL);
        }
        
        // 获取任务
        if (pool->task_count > 0) {
            task = pool->task_queue[pool->queue_head];
            pool->queue_head = (pool->queue_head + 1) % pool->queue_size;
            pool->task_count--;
            got_task = 1;
        }
        
        pthread_mutex_unlock(&pool->queue_mutex);
        
        // 执行任务
        if (got_task && task.handler && task.client) {
            log_message("线程 %lu 处理客户端请求: fd %d", 
                       (unsigned long)pthread_self(), task.client->fd);
            
            task.handler(task.client);
        }
    }
    
    return NULL;
}

// 获取线程池状态
void thread_pool_get_stats(thread_pool_t *pool, int *active_threads, int *queue_size) {
    if (!pool) {
        if (active_threads) *active_threads = 0;
        if (queue_size) *queue_size = 0;
        return;
    }
    
    pthread_mutex_lock(&pool->queue_mutex);
    if (active_threads) *active_threads = pool->thread_count;
    if (queue_size) *queue_size = pool->task_count;
    pthread_mutex_unlock(&pool->queue_mutex);
}
