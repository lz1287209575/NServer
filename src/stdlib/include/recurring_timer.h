/**
 * @file recurring_timer.h
 * @brief 循环定时器模块，提供循环定时器。
 */

#ifndef RECURRING_TIMER_H
#define RECURRING_TIMER_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 循环定时器结构体。
 */
typedef struct recurring_timer {
    int64_t interval_ms;
    bool is_running;
    mutex_t mutex;
    condition_t cond;
    thread_t worker_thread;
} recurring_timer_t;

/**
 * @brief 定时器回调类型。
 *
 * @param user_data 用户数据。
 */
typedef void (*recurring_timer_callback_t)(void* user_data);

/**
 * @brief 创建循环定时器。
 *
 * @param interval_ms 间隔时间（毫秒）。
 * @param callback 回调函数。
 * @param user_data 用户数据。
 * @return recurring_timer_t* 定时器指针，失败返回NULL。
 */
NSERVER_API recurring_timer_t* recurring_timer_create(int64_t interval_ms, 
                                                      recurring_timer_callback_t callback, 
                                                      void* user_data);

/**
 * @brief 销毁循环定时器。
 *
 * @param timer 定时器指针。
 */
NSERVER_API void recurring_timer_destroy(recurring_timer_t* timer);

/**
 * @brief 启动循环定时器。
 *
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError recurring_timer_start(recurring_timer_t* timer);

/**
 * @brief 停止循环定时器。
 *
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError recurring_timer_stop(recurring_timer_t* timer);

/**
 * @brief 检查是否正在运行。
 *
 * @param timer 定时器指针。
 * @return bool 是否正在运行。
 */
NSERVER_API bool recurring_timer_is_running(const recurring_timer_t* timer);

#ifdef __cplusplus
}
#endif

#endif
