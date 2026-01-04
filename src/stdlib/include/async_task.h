/**
 * @file async_task.h
 * @brief 异步任务模块，提供异步任务执行机制。
 */

#ifndef ASYNC_TASK_H
#define ASYNC_TASK_H

#include "common.h"
#include "error_codes.h"
#include "atomic.h"
#include "mutex.h"
#include "condition.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 异步任务状态枚举。
 */
typedef enum async_task_state {
    ASYNC_TASK_PENDING,
    ASYNC_TASK_RUNNING,
    ASYNC_TASK_COMPLETED,
    ASYNC_TASK_FAILED,
    ASYNC_TASK_CANCELLED
} async_task_state_t;

/**
 * @brief 异步任务函数类型。
 *
 * @param arg 任务参数。
 * @param result 结果缓冲区。
 */
typedef void (*async_task_func_t)(void* arg, void* result);

/**
 * @brief 异步任务结构体。
 */
typedef struct async_task {
    uint64_t task_id;
    async_task_func_t func;
    void* arg;
    void* result;
    size_t result_size;
    async_task_state_t state;
    int priority;
    mutex_t mutex;
    condition_t cond;
    atomic_int_t ref_count;
    int64_t submit_time;
    int64_t start_time;
    int64_t finish_time;
    bool is_cancelled;
} async_task_t;

/**
 * @brief 异步任务统计信息。
 */
typedef struct async_task_stats {
    async_task_state_t state;
    int priority;
    int64_t run_time_ms;
    int64_t wait_time_ms;
    bool is_cancelled;
} async_task_stats_t;

/**
 * @brief 初始化异步任务。
 *
 * @param task 任务结构体指针。
 * @param func 任务函数。
 * @param arg 任务参数。
 * @param result_size 结果大小。
 * @param name 任务名称。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_init(async_task_t* task, async_task_func_t func, 
                                         void* arg, size_t result_size, const char* name);

/**
 * @brief 清理异步任务。
 *
 * @param task 任务结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_cleanup(async_task_t* task);

/**
 * @brief 执行异步任务。
 *
 * @param task 任务结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_execute(async_task_t* task);

/**
 * @brief 取消异步任务。
 *
 * @param task 任务结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_cancel(async_task_t* task);

/**
 * @brief 获取异步任务状态。
 *
 * @param task 任务结构体指针。
 * @return async_task_state_t 任务状态。
 */
NSERVER_API async_task_state_t async_task_get_state(const async_task_t* task);

/**
 * @brief 等待异步任务完成。
 *
 * @param task 任务结构体指针。
 * @param timeout_ms 超时时间（毫秒），-1表示无限等待。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_wait(async_task_t* task, int64_t timeout_ms);

/**
 * @brief 获取异步任务结果。
 *
 * @param task 任务结构体指针。
 * @return void* 结果指针。
 */
NSERVER_API void* async_task_get_result(async_task_t* task);

/**
 * @brief 获取异步任务统计信息。
 *
 * @param task 任务结构体指针。
 * @param stats 统计信息结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError async_task_get_stats(const async_task_t* task, async_task_stats_t* stats);

/**
 * @brief 获取异步任务ID。
 *
 * @param task 任务结构体指针。
 * @return uint64_t 任务ID。
 */
NSERVER_API uint64_t async_task_get_id(const async_task_t* task);

#ifdef __cplusplus
}
#endif

#endif
