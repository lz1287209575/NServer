/**
 * @file timer.h
 * @brief 定时器模块，提供基础的单次和循环定时器。
 */

#ifndef TIMER_H
#define TIMER_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 定时器类型枚举。
 */
typedef enum timer_type {
    TIMER_TYPE_ONESHOT,
    TIMER_TYPE_RECURRING
} timer_type_t;

/**
 * @brief 定时器状态枚举。
 */
typedef enum timer_state {
    TIMER_STATE_STOPPED,
    TIMER_STATE_RUNNING,
    TIMER_STATE_PAUSED,
    TIMER_STATE_EXPIRED
} timer_state_t;

/**
 * @brief 定时器ID类型。
 */
typedef uint64_t timer_id_t;

#define INVALID_TIMER_ID ((timer_id_t)0)

/**
 * @brief 定时器配置结构体。
 */
typedef struct timer_config {
    timer_type_t type;
    int64_t interval_ms;
    int64_t initial_delay_ms;
    bool auto_reset;
} timer_config_t;

/**
 * @brief 定时器回调类型。
 *
 * @param user_data 用户数据。
 */
typedef void (*timer_callback_t)(void* user_data);

/**
 * @brief 定时器统计信息。
 */
typedef struct timer_stats {
    timer_state_t state;
    int64_t interval_ms;
    int64_t total_fire_count;
    int64_t total_run_time_ms;
    double avg_fire_interval_ms;
    double min_fire_interval_ms;
    double max_fire_interval_ms;
    int64_t last_fire_time;
} timer_stats_t;

/**
 * @brief 创建定时器。
 *
 * @param config 配置结构体指针。
 * @return timer_id_t 定时器ID，失败返回INVALID_TIMER_ID。
 */
NSERVER_API timer_id_t timer_create(timer_config_t* config);

/**
 * @brief 销毁定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_destroy(timer_id_t timer_id);

/**
 * @brief 启动定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_start(timer_id_t timer_id);

/**
 * @brief 停止定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_stop(timer_id_t timer_id);

/**
 * @brief 暂停定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_pause(timer_id_t timer_id);

/**
 * @brief 恢复定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_resume(timer_id_t timer_id);

/**
 * @brief 重置定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_reset(timer_id_t timer_id);

/**
 * @brief 设置回调函数。
 *
 * @param timer_id 定时器ID。
 * @param callback 回调函数指针。
 * @param user_data 用户数据。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_set_callback(timer_id_t timer_id, timer_callback_t callback, void* user_data);

/**
 * @brief 获取回调函数。
 *
 * @param timer_id 定时器ID。
 * @return timer_callback_t 回调函数指针。
 */
NSERVER_API timer_callback_t timer_get_callback(timer_id_t timer_id);

/**
 * @brief 获取用户数据。
 *
 * @param timer_id 定时器ID。
 * @return void* 用户数据指针。
 */
NSERVER_API void* timer_get_user_data(timer_id_t timer_id);

/**
 * @brief 获取定时器状态。
 *
 * @param timer_id 定时器ID。
 * @return timer_state_t 定时器状态。
 */
NSERVER_API timer_state_t timer_get_state(timer_id_t timer_id);

/**
 * @brief 获取定时器类型。
 *
 * @param timer_id 定时器ID。
 * @return timer_type_t 定时器类型。
 */
NSERVER_API timer_type_t timer_get_type(timer_id_t timer_id);

/**
 * @brief 获取触发次数。
 *
 * @param timer_id 定时器ID。
 * @return int64_t 触发次数。
 */
NSERVER_API int64_t timer_get_fire_count(timer_id_t timer_id);

/**
 * @brief 获取统计信息。
 *
 * @param timer_id 定时器ID。
 * @param stats 统计信息结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_get_stats(timer_id_t timer_id, timer_stats_t* stats);

/**
 * @brief 获取下一次触发时间。
 *
 * @param timer_id 定时器ID。
 * @return int64_t 下一次触发时间（毫秒）。
 */
NSERVER_API int64_t timer_get_next_fire_time(timer_id_t timer_id);

/**
 * @brief 检查定时器是否激活。
 *
 * @param timer_id 定时器ID。
 * @return bool 是否激活。
 */
NSERVER_API bool timer_is_active(timer_id_t timer_id);

/**
 * @brief 设置间隔时间。
 *
 * @param timer_id 定时器ID。
 * @param interval_ms 间隔时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_set_interval(timer_id_t timer_id, int64_t interval_ms);

/**
 * @brief 获取间隔时间。
 *
 * @param timer_id 定时器ID。
 * @return int64_t 间隔时间（毫秒）。
 */
NSERVER_API int64_t timer_get_interval(timer_id_t timer_id);

/**
 * @brief 设置初始延迟。
 *
 * @param timer_id 定时器ID。
 * @param delay_ms 初始延迟（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_set_initial_delay(timer_id_t timer_id, int64_t delay_ms);

/**
 * @brief 设置自动重置。
 *
 * @param timer_id 定时器ID。
 * @param auto_reset 是否自动重置。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_set_auto_reset(timer_id_t timer_id, bool auto_reset);

/**
 * @brief 修改定时器配置。
 *
 * @param timer_id 定时器ID。
 * @param config 配置结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_reconfigure(timer_id_t timer_id, timer_config_t* config);

/**
 * @brief 触发定时器（立即触发一次）。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_fire_now(timer_id_t timer_id);

/**
 * @brief 取消定时器。
 *
 * @param timer_id 定时器ID。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_cancel(timer_id_t timer_id);

/**
 * @brief 检查定时器是否过期。
 *
 * @param timer_id 定时器ID。
 * @return bool 是否过期。
 */
NSERVER_API bool timer_is_expired(timer_id_t timer_id);

#ifdef __cplusplus
}
#endif

#endif
