/**
 * @file coroutine_scheduler.h
 * @brief 协程调度器模块，提供协程调度器。
 */

#ifndef COROUTINE_SCHEDULER_H
#define COROUTINE_SCHEDULER_H

#include "common.h"
#include "error_codes.h"
#include "coroutine_context.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 协程队列结构体。
 */
typedef struct coroutine_queue {
    coroutine_context_t** contexts;
    int capacity;
    int size;
    mutex_t mutex;
} coroutine_queue_t;

/**
 * @brief 工作线程结构体。
 */
typedef struct worker_thread {
    thread_t thread;
    int worker_id;
    coroutine_queue_t* local_queue;
    struct coroutine_scheduler* scheduler;
    bool is_running;
} worker_thread_t;

/**
 * @brief 协程调度器结构体。
 */
typedef struct coroutine_scheduler {
    worker_thread_t* workers;
    int worker_count;
    coroutine_queue_t** queues;
    int queue_count;
    mutex_t global_mutex;
    coroutine_context_t* current;
    int64_t total_switches;
    char name[64];
    bool is_running;
} coroutine_scheduler_t;

/**
 * @brief 协程调度器统计信息。
 */
typedef struct coroutine_scheduler_stats {
    int worker_count;
    int64_t total_coroutines;
    int64_t active_coroutines;
    int64_t total_switches;
    double avg_switch_time_ns;
} coroutine_scheduler_stats_t;

/**
 * @brief 初始化协程调度器。
 *
 * @param scheduler 调度器结构体指针。
 * @param worker_count 工作线程数量。
 * @param name 名称。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_init(coroutine_scheduler_t* scheduler, int worker_count, const char* name);

/**
 * @brief 销毁协程调度器。
 *
 * @param scheduler 调度器结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_destroy(coroutine_scheduler_t* scheduler);

/**
 * @brief 启动协程调度器。
 *
 * @param scheduler 调度器结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_start(coroutine_scheduler_t* scheduler);

/**
 * @brief 停止协程调度器。
 *
 * @param scheduler 调度器结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_stop(coroutine_scheduler_t* scheduler);

/**
 * @brief 添加协程到调度器。
 *
 * @param scheduler 调度器结构体指针。
 * @param ctx 协程上下文指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_add(coroutine_scheduler_t* scheduler, coroutine_context_t* ctx);

/**
 * @brief 移除协程。
 *
 * @param scheduler 调度器结构体指针。
 * @param coroutine_id 协程ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_remove(coroutine_scheduler_t* scheduler, uint64_t coroutine_id);

/**
 * @brief 让出协程。
 *
 * @param scheduler 调度器结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_yield(coroutine_scheduler_t* scheduler);

/**
 * @brief 恢复协程。
 *
 * @param scheduler 调度器结构体指针。
 * @param coroutine_id 协程ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_resume(coroutine_scheduler_t* scheduler, uint64_t coroutine_id);

/**
 * @brief 获取协程调度器统计信息。
 *
 * @param scheduler 调度器结构体指针。
 * @param stats 统计信息结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_scheduler_get_stats(coroutine_scheduler_t* scheduler, coroutine_scheduler_stats_t* stats);

#ifdef __cplusplus
}
#endif

#endif
