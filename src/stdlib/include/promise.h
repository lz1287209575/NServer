/**
 * @file promise.h
 * @brief Promise模块，提供异步结果设置。
 */

#ifndef PROMISE_H
#define PROMISE_H

#include "common.h"
#include "error_codes.h"
#include "future.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Promise结构体。
 */
typedef struct promise {
  future_t *future;
} promise_t;

/**
 * @brief 创建Promise。
 *
 * @return promise_t* Promise指针，失败返回NULL。
 */
NSERVER_API promise_t *promise_create(void);

/**
 * @brief 销毁Promise。
 *
 * @param promise Promise指针。
 */
NSERVER_API void promise_destroy(promise_t *promise);

/**
 * @brief 设置值。
 *
 * @param promise Promise指针。
 * @param value 值指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError promise_set_value(promise_t *promise, void *value);

/**
 * @brief 获取Future。
 *
 * @param promise Promise指针。
 * @return future_t* Future指针。
 */
NSERVER_API future_t *promise_get_future(promise_t *promise);

#ifdef __cplusplus
}
#endif

#endif
