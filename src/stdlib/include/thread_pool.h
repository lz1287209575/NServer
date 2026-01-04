/**
 * @file thread_pool.h
 * @brief 线程池模块，提供线程池实现。
 */

#ifndef THREAD_POOL_H
#define THREAD_POOL_H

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
typedef void (*task_func_t)(void* arg);

/**
 * @brief 任务结构体。
 */
typedef struct task {
    task_func_t func;
    void* arg;
    struct task* next;
} task_t;

/**
 * @brief 线程池结构体。
 */
typedef struct thread_pool {
    thread_t* threads;
    size_t thread_count;
    task_t* task_queue_head;
    task_t* task_queue_tail;
    mutex_t queue_mutex;
    condition_t queue_cond;
    bool shutdown;
    size_t queue_size;
} thread_pool_t;

/**
 * @brief 创建线程池。
 *
 * @param thread_count 线程数量。
 * @return thread_pool_t* 线程池指针，失败返回NULL。
 */
NSERVER_API thread_pool_t* thread_pool_create(size_t thread_count);

/**
 * @brief 销毁线程池。
 *
 * @param pool 线程池指针。
 */
NSERVER_API void thread_pool_destroy(thread_pool_t* pool);

/**
 * @brief 提交任务。
 *
 * @param pool 线程池指针。
 * @param func 任务函数。
 * @param arg 参数。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError thread_pool_submit(thread_pool_t* pool, task_func_t func, void* arg);

/**
 * @brief 等待所有任务完成。
 *
 * @param pool 线程池指针。
 */
NSERVER_API void thread_pool_wait_all(thread_pool_t* pool);

/**
 * @brief 获取线程数量。
 *
 * @param pool 线程池指针。
 * @return size_t 线程数量。
 */
NSERVER_API size_t thread_pool_get_thread_count(const thread_pool_t* pool);

/**
 * @brief 获取队列大小。
 *
 * @param pool 线程池指针。
 * @return size_t 队列大小。
 */
NSERVER_API size_t thread_pool_get_queue_size(const thread_pool_t* pool);

#ifdef __cplusplus
}
#endif

#endif
