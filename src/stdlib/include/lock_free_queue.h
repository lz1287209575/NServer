/**
 * @file lock_free_queue.h
 * @brief 无锁队列模块，提供线程安全的无锁队列实现。
 */

#ifndef LOCK_FREE_QUEUE_H
#define LOCK_FREE_QUEUE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 无锁队列节点结构体。
 */
typedef struct lock_free_queue_node {
    void* data;
    struct lock_free_queue_node* next;
} lock_free_queue_node_t;

/**
 * @brief 无锁队列结构体。
 */
typedef struct lock_free_queue {
    lock_free_queue_node_t* head;
    lock_free_queue_node_t* tail;
    atomic_ptr_t dummy;
} lock_free_queue_t;

/**
 * @brief 创建无锁队列。
 *
 * @return lock_free_queue_t* 队列指针，失败返回NULL。
 */
NSERVER_API lock_free_queue_t* lock_free_queue_create(void);

/**
 * @brief 销毁无锁队列。
 *
 * @param queue 队列指针。
 */
NSERVER_API void lock_free_queue_destroy(lock_free_queue_t* queue);

/**
 * @brief 入队。
 *
 * @param queue 队列指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError lock_free_queue_enqueue(lock_free_queue_t* queue, void* data);

/**
 * @brief 出队。
 *
 * @param queue 队列指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError lock_free_queue_dequeue(lock_free_queue_t* queue, void** data);

/**
 * @brief 判断队列是否为空。
 *
 * @param queue 队列指针。
 * @return bool 是否为空。
 */
NSERVER_API bool lock_free_queue_is_empty(const lock_free_queue_t* queue);

/**
 * @brief 获取队列大小。
 *
 * @param queue 队列指针。
 * @return size_t 队列大小。
 */
NSERVER_API size_t lock_free_queue_size(const lock_free_queue_t* queue);

#ifdef __cplusplus
}
#endif

#endif
