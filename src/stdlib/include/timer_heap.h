/**
 * @file timer_heap.h
 * @brief 定时器堆模块，提供基于堆的定时器管理。
 */

#ifndef TIMER_HEAP_H
#define TIMER_HEAP_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 定时器堆元素结构体。
 */
typedef struct timer_heap_entry {
    int64_t expiry_time_ms;
    void* timer;
} timer_heap_entry_t;

/**
 * @brief 定时器堆结构体。
 */
typedef struct timer_heap {
    timer_heap_entry_t* entries;
    size_t size;
    size_t capacity;
} timer_heap_t;

/**
 * @brief 创建定时器堆。
 *
 * @param initial_capacity 初始容量。
 * @return timer_heap_t* 堆指针，失败返回NULL。
 */
NSERVER_API timer_heap_t* timer_heap_create(size_t initial_capacity);

/**
 * @brief 销毁定时器堆。
 *
 * @param heap 堆指针。
 */
NSERVER_API void timer_heap_destroy(timer_heap_t* heap);

/**
 * @brief 插入定时器。
 *
 * @param heap 堆指针。
 * @param expiry_time_ms 到期时间。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_heap_push(timer_heap_t* heap, int64_t expiry_time_ms, void* timer);

/**
 * @brief 弹出最早到期的定时器。
 *
 * @param heap 堆指针。
 * @param expiry_time_ms 到期时间指针。
 * @param timer 定时器指针指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_heap_pop(timer_heap_t* heap, int64_t* expiry_time_ms, void** timer);

/**
 * @brief 获取最早到期的定时器。
 *
 * @param heap 堆指针。
 * @param expiry_time_ms 到期时间指针。
 * @param timer 定时器指针指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_heap_peek(timer_heap_t* heap, int64_t* expiry_time_ms, void** timer);

/**
 * @brief 判断堆是否为空。
 *
 * @param heap 堆指针。
 * @return bool 是否为空。
 */
NSERVER_API bool timer_heap_is_empty(const timer_heap_t* heap);

/**
 * @brief 获取堆大小。
 *
 * @param heap 堆指针。
 * @return size_t 堆大小。
 */
NSERVER_API size_t timer_heap_size(const timer_heap_t* heap);

/**
 * @brief 获取堆容量。
 *
 * @param heap 堆指针。
 * @return size_t 堆容量。
 */
NSERVER_API size_t timer_heap_capacity(const timer_heap_t* heap);

#ifdef __cplusplus
}
#endif

#endif
