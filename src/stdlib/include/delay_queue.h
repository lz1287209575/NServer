/**
 * @file delay_queue.h
 * @brief 延迟队列模块，提供延迟队列实现。
 */

#ifndef DELAY_QUEUE_H
#define DELAY_QUEUE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 延迟队列结构体。
 */
typedef struct delay_queue {
    void** data;
    size_t size;
    size_t capacity;
    mutex_t mutex;
    condition_t cond;
} delay_queue_t;

/**
 * @brief 比较函数类型。
 *
 * @param a 元素a。
 * @param b 元素b。
 * @return int 小于0表示a<b，等于0表示相等，大于0表示a>b。
 */
typedef int (*delay_queue_compare_t)(const void* a, const void* b);

/**
 * @brief 创建延迟队列。
 *
 * @param initial_capacity 初始容量。
 * @param compare 比较函数。
 * @return delay_queue_t* 队列指针，失败返回NULL。
 */
NSERVER_API delay_queue_t* delay_queue_create(size_t initial_capacity, delay_queue_compare_t compare);

/**
 * @brief 销毁延迟队列。
 *
 * @param queue 队列指针。
 */
NSERVER_API void delay_queue_destroy(delay_queue_t* queue);

/**
 * @brief 入队。
 *
 * @param queue 队列指针。
 * @param element 元素指针。
 * @param delay_ms 延迟时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError delay_queue_enqueue(delay_queue_t* queue, void* element, int64_t delay_ms);

/**
 * @brief 出队（阻塞）。
 *
 * @param queue 队列指针。
 * @param element 元素指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError delay_queue_dequeue(delay_queue_t* queue, void** element, int64_t timeout_ms);

/**
 * @brief 获取队列大小。
 *
 * @param queue 队列指针。
 * @return size_t 队列大小。
 */
NSERVER_API size_t delay_queue_size(const delay_queue_t* queue);

/**
 * @brief 判断队列是否为空。
 *
 * @param queue 队列指针。
 * @return bool 是否为空。
 */
NSERVER_API bool delay_queue_is_empty(const delay_queue_t* queue);

#ifdef __cplusplus
}
#endif

#endif
