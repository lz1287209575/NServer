/**
 * @file future.h
 * @brief Future模块，提供异步结果获取。
 */

#ifndef FUTURE_H
#define FUTURE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Future结构体。
 */
typedef struct future {
    void* value;
    bool is_ready;
    mutex_t mutex;
    condition_t cond;
} future_t;

/**
 * @brief 创建Future。
 *
 * @return future_t* Future指针，失败返回NULL。
 */
NSERVER_API future_t* future_create(void);

/**
 * @brief 销毁Future。
 *
 * @param future Future指针。
 */
NSERVER_API void future_destroy(future_t* future);

/**
 * @brief 设置值。
 *
 * @param future Future指针。
 * @param value 值指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError future_set_value(future_t* future, void* value);

/**
 * @brief 获取值（阻塞）。
 *
 * @param future Future指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return void* 值指针。
 */
NSERVER_API void* future_get_value(future_t* future, int64_t timeout_ms);

/**
 * @brief 检查是否就绪。
 *
 * @param future Future指针。
 * @return bool 是否就绪。
 */
NSERVER_API bool future_is_ready(const future_t* future);

/**
 * @brief 等待就绪。
 *
 * @param future Future指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError future_wait(future_t* future, int64_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
