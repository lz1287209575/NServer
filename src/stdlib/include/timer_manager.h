/**
 * @file timer_manager.h
 * @brief 定时器管理器模块，提供定时器管理。
 */

#ifndef TIMER_MANAGER_H
#define TIMER_MANAGER_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 定时器管理器结构体。
 */
typedef struct timer_manager {
    void* timer_heap;
    thread_t worker_thread;
    mutex_t mutex;
    condition_t cond;
    bool is_running;
} timer_manager_t;

/**
 * @brief 创建定时器管理器。
 *
 * @return timer_manager_t* 管理器指针，失败返回NULL。
 */
NSERVER_API timer_manager_t* timer_manager_create(void);

/**
 * @brief 销毁定时器管理器。
 *
 * @param manager 管理器指针。
 */
NSERVER_API void timer_manager_destroy(timer_manager_t* manager);

/**
 * @brief 启动定时器管理器。
 *
 * @param manager 管理器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_manager_start(timer_manager_t* manager);

/**
 * @brief 停止定时器管理器。
 *
 * @param manager 管理器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_manager_stop(timer_manager_t* manager);

/**
 * @brief 添加定时器。
 *
 * @param manager 管理器指针。
 * @param expiry_time_ms 到期时间。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_manager_add(timer_manager_t* manager, int64_t expiry_time_ms, void* timer);

/**
 * @brief 移除定时器。
 *
 * @param manager 管理器指针。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_manager_remove(timer_manager_t* manager, void* timer);

#ifdef __cplusplus
}
#endif

#endif
