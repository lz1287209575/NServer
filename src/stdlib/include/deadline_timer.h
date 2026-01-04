/**
 * @file deadline_timer.h
 * @brief 截止定时器模块，提供一次性定时器。
 */

#ifndef DEADLINE_TIMER_H
#define DEADLINE_TIMER_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 截止定时器结构体。
 */
typedef struct deadline_timer {
    int64_t expiry_time_ms;
    bool is_expired;
    mutex_t mutex;
} deadline_timer_t;

/**
 * @brief 创建截止定时器。
 *
 * @param delay_ms 延迟时间（毫秒）。
 * @return deadline_timer_t* 定时器指针，失败返回NULL。
 */
NSERVER_API deadline_timer_t* deadline_timer_create(int64_t delay_ms);

/**
 * @brief 销毁截止定时器。
 *
 * @param timer 定时器指针。
 */
NSERVER_API void deadline_timer_destroy(deadline_timer_t* timer);

/**
 * @brief 等待截止定时器。
 *
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError deadline_timer_wait(deadline_timer_t* timer);

/**
 * @brief 检查是否已过期。
 *
 * @param timer 定时器指针。
 * @return bool 是否已过期。
 */
NSERVER_API bool deadline_timer_is_expired(const deadline_timer_t* timer);

/**
 * @brief 获取剩余时间。
 *
 * @param timer 定时器指针。
 * @return int64_t 剩余时间（毫秒）。
 */
NSERVER_API int64_t deadline_timer_get_remaining(const deadline_timer_t* timer);

#ifdef __cplusplus
}
#endif

#endif
