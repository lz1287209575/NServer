/**
 * @file timer_queue.h
 * @brief 定时器队列模块，提供基于队列的定时器管理。
 */

#ifndef TIMER_QUEUE_H
#define TIMER_QUEUE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 定时器队列元素结构体。
 */
typedef struct timer_queue_entry {
    int64_t expiry_time_ms;
    void* timer;
    struct timer_queue_entry* next;
} timer_queue_entry_t;

/**
 * @brief 定时器队列结构体。
 */
typedef struct timer_queue {
    timer_queue_entry_t* head;
    timer_queue_entry_t* tail;
    mutex_t mutex;
} timer_queue_t;

/**
 * @brief 创建定时器队列。
 *
 * @return timer_queue_t* 队列指针，失败返回NULL。
 */
NSERVER_API timer_queue_t* timer_queue_create(void);

/**
 * @brief 销毁定时器队列。
 *
 * @param queue 队列指针。
 */
NSERVER_API void timer_queue_destroy(timer_queue_t* queue);

/**
 * @brief 插入定时器。
 *
 * @param queue 队列指针。
 * @param expiry_time_ms 到期时间。
 * @param timer 定时器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_queue_insert(timer_queue_t* queue, int64_t expiry_time_ms, void* timer);

/**
 * @brief 获取最早到期的定时器。
 *
 * @param queue 队列指针。
 * @param expiry_time_ms 到期时间指针。
 * @param timer 定时器指针指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_queue_pop(timer_queue_t* queue, int64_t* expiry_time_ms, void** timer);

/**
 * @brief 查看最早到期的定时器。
 *
 * @param queue 队列指针。
 * @param expiry_time_ms 到期时间指针。
 * @param timer 定时器指针指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError timer_queue_peek(timer_queue_t* queue, int64_t* expiry_time_ms, void** timer);

/**
 * @brief 判断队列是否为空。
 *
 * @param queue 队列指针。
 * @return bool 是否为空。
 */
NSERVER_API bool timer_queue_is_empty(const timer_queue_t* queue);

/**
 * @brief 获取队列大小。
 *
 * @param queue 队列指针。
 * @return size_t 队列大小。
 */
NSERVER_API size_t timer_queue_size(const timer_queue_t* queue);

#ifdef __cplusplus
}
#endif

#endif
