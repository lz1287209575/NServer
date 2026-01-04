/**
 * @file work_stealing_pool.h
 * @brief 工作窃取池模块，提供工作窃取线程池。
 */

#ifndef WORK_STEALING_POOL_H
#define WORK_STEALING_POOL_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 任务函数类型。
 *
 * @param arg 参数。
 */
typedef void (*work_task_func_t)(void* arg);

/**
 * @brief 工作窃取任务结构体。
 */
typedef struct work_task {
    work_task_func_t func;
    void* arg;
} work_task_t;

/**
 * @brief 工作窃取任务队列结构体。
 */
typedef struct work_task_queue {
    work_task_t* tasks;
    int capacity;
    int size;
    int head;
    int tail;
} work_task_queue_t;

/**
 * @brief 工作线程结构体。
 */
typedef struct work_thread {
    thread_t thread;
    int worker_id;
    work_task_queue_t* local_queue;
    struct work_stealing_pool* pool;
    bool is_running;
} work_thread_t;

/**
 * @brief 工作窃取池结构体。
 */
typedef struct work_stealing_pool {
    work_thread_t* workers;
    int worker_count;
    mutex_t global_mutex;
    condition_t global_cond;
    bool shutdown;
} work_stealing_pool_t;

/**
 * @brief 创建工作窃取池。
 *
 * @param worker_count 工作线程数量。
 * @return work_stealing_pool_t* 池指针，失败返回NULL。
 */
NSERVER_API work_stealing_pool_t* work_stealing_pool_create(int worker_count);

/**
 * @brief 销毁工作窃取池。
 *
 * @param pool 池指针。
 */
NSERVER_API void work_stealing_pool_destroy(work_stealing_pool_t* pool);

/**
 * @brief 提交任务。
 *
 * @param pool 池指针。
 * @param func 任务函数。
 * @param arg 参数。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError work_stealing_pool_submit(work_stealing_pool_t* pool, 
                                                     work_task_func_t func, 
                                                     void* arg);

/**
 * @brief 等待所有任务完成。
 *
 * @param pool 池指针。
 */
NSERVER_API void work_stealing_pool_wait_all(work_stealing_pool_t* pool);

#ifdef __cplusplus
}
#endif

#endif
