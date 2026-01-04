/**
 * @file timer_wheel.h
 * @brief 时间轮定时器模块，提供时间轮实现。
 */

#ifndef TIMER_WHEEL_H
#define TIMER_WHEEL_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 时间轮结构体。
 */
typedef struct timer_wheel {
    void** slots;
    size_t slot_count;
    size_t current_slot;
    int64_t tick_interval_ms;
    thread_t worker_thread;
    mutex_t mutex;
    condition_t cond;
    bool is_running;
} timer_wheel_t;

/**
 * @brief 创建时间轮。
 *
 * @param slot_count 插槽数量。
 * @param tick_interval_ms 时间片间隔。
 * @return timer_wheel_t* 时间轮指针，失败返回NULL。
 */
NSERVER_API timer_wheel_t* timer_wheel_create(size_t slot_count, int64_t tick_interval_ms);

/**
 * @brief 销毁时间轮。
 *
 * @param wheel 时间轮指针。
 */
NSERVER_API void timer_wheel_destroy(timer_wheel_t* wheel);

/**
 * @brief 启动时间轮。
 *
 * @param wheel 时间轮指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_wheel_start(timer_wheel_t* wheel);

/**
 * @brief 停止时间轮。
 *
 * @param wheel 时间轮指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_wheel_stop(timer_wheel_t* wheel);

/**
 * @brief 添加定时器。
 *
 * @param wheel 时间轮指针。
 * @param delay_ms 延迟时间。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_wheel_add(timer_wheel_t* wheel, int64_t delay_ms, void* timer);

/**
 * @brief 移除定时器。
 *
 * @param wheel 时间轮指针。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_wheel_remove(timer_wheel_t* wheel, void* timer);

#ifdef __cplusplus
}
#endif

#endif
