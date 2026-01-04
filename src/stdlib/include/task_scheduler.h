/**
 * @file task_scheduler.h
 * @brief 任务调度器模块，提供任务调度器。
 */

#ifndef TASK_SCHEDULER_H
#define TASK_SCHEDULER_H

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
typedef void (*scheduler_task_func_t)(void* arg);

/**
 * @brief 任务结构体。
 */
typedef struct scheduler_task {
    scheduler_task_func_t func;
    void* arg;
    int64_t execute_time_ms;
    struct scheduler_task* next;
} scheduler_task_t;

/**
 * @brief 任务调度器结构体。
 */
typedef struct task_scheduler {
    scheduler_task_t* task_list;
    thread_t worker_thread;
    mutex_t mutex;
    condition_t cond;
    bool is_running;
} task_scheduler_t;

/**
 * @brief 创建任务调度器。
 *
 * @return task_scheduler_t* 调度器指针，失败返回NULL。
 */
NSERVER_API task_scheduler_t* task_scheduler_create(void);

/**
 * @brief 销毁任务调度器。
 *
 * @param scheduler 调度器指针。
 */
NSERVER_API void task_scheduler_destroy(task_scheduler_t* scheduler);

/**
 * @brief 启动任务调度器。
 *
 * @param scheduler 调度器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError task_scheduler_start(task_scheduler_t* scheduler);

/**
 * @brief 停止任务调度器。
 *
 * @param scheduler 调度器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError task_scheduler_stop(task_scheduler_t* scheduler);

/**
 * @brief 添加定时任务。
 *
 * @param scheduler 调度器指针。
 * @param func 任务函数。
 * @param arg 参数。
 * @param delay_ms 延迟时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVERAPI NServerError task_scheduler_schedule(task_scheduler_t* scheduler, 
                                               scheduler_task_func_t func, 
                                               void* arg, 
                                               int64_t delay_ms);

/**
 * @brief 添加周期任务。
 *
 * @param scheduler 调度器指针。
 * @param func 任务函数。
 * @param arg 参数。
 * @param interval_ms 间隔时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError task_scheduler_schedule_recurring(task_scheduler_t* scheduler, 
                                                          scheduler_task_func_t func, 
                                                          void* arg, 
                                                          int64_t interval_ms);

#ifdef __cplusplus
}
#endif

#endif
