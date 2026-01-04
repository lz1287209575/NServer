#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 优先级比较函数指针类型。
 *
 * @param a 第一个元素。
 * @param b 第二个元素。
 * @return int 小于 0 表示 a < b，等于 0 表示相等，大于 0 表示 a > b。
 */
typedef int (*priority_cmp_func_t)(const void* a, const void* b);

/**
 * @brief 优先级队列结构体。
 *
 * 基于堆实现的优先级队列，支持高效的最值查询和删除。
 */
typedef struct {
    void** data;                 // 数据数组
    size_t size;                 // 当前元素数量
    size_t capacity;             // 数组容量
    size_t element_size;         // 元素大小
    priority_cmp_func_t cmp_func; // 比较函数
} priority_queue_t;

/**
 * @brief 创建优先级队列。
 *
 * @param element_size 元素大小。
 * @param cmp_func 比较函数指针。
 * @return priority_queue_t* 优先级队列指针，失败返回 NULL。
 */
NSERVER_API priority_queue_t* priority_queue_create(size_t element_size, priority_cmp_func_t cmp_func);

/**
 * @brief 销毁优先级队列。
 *
 * @param pq 优先级队列指针。
 */
NSERVER_API void priority_queue_destroy(priority_queue_t* pq);

/**
 * @brief 向优先级队列插入元素。
 *
 * @param pq 优先级队列指针。
 * @param element 要插入的元素。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError priority_queue_push(priority_queue_t* pq, const void* element);

/**
 * @brief 从优先级队列取出并删除优先级最高的元素。
 *
 * @param pq 优先级队列指针。
 * @param element 接收元素的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError priority_queue_pop(priority_queue_t* pq, void* element);

/**
 * @brief 查看优先级队列中优先级最高的元素（不删除）。
 *
 * @param pq 优先级队列指针。
 * @param element 接收元素的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError priority_queue_peek(const priority_queue_t* pq, void* element);

/**
 * @brief 获取优先级队列中的元素数量。
 *
 * @param pq 优先级队列指针。
 * @return size_t 元素数量。
 */
NSERVER_API size_t priority_queue_size(const priority_queue_t* pq);

/**
 * @brief 检查优先级队列是否为空。
 *
 * @param pq 优先级队列指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool priority_queue_empty(const priority_queue_t* pq);

/**
 * @brief 清空优先级队列。
 *
 * @param pq 优先级队列指针。
 */
NSERVER_API void priority_queue_clear(priority_queue_t* pq);

#ifdef __cplusplus
}
#endif

#endif
