/**
 * @file object_pool.h
 * @brief 对象池模块，提供对象池实现。
 */

#ifndef OBJECT_POOL_H
#define OBJECT_POOL_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 对象池结构体。
 */
typedef struct object_pool {
    void** objects;
    size_t size;
    size_t capacity;
    size_t object_size;
    mutex_t mutex;
    bool thread_safe;
} object_pool_t;

/**
 * @brief 创建对象池。
 *
 * @param object_size 对象大小。
 * @param initial_capacity 初始容量。
 * @param thread_safe 是否线程安全。
 * @return object_pool_t* 对象池指针，失败返回NULL。
 */
NSERVER_API object_pool_t* object_pool_create(size_t object_size, size_t initial_capacity, bool thread_safe);

/**
 * @brief 销毁对象池。
 *
 * @param pool 对象池指针。
 */
NSERVER_API void object_pool_destroy(object_pool_t* pool);

/**
 * @brief 获取对象。
 *
 * @param pool 对象池指针。
 * @return void* 对象指针，失败返回NULL。
 */
NSERVER_API void* object_pool_acquire(object_pool_t* pool);

/**
 * @brief 归还对象。
 *
 * @param pool 对象池指针。
 * @param object 对象指针。
 */
NSERVER_API void object_pool_release(object_pool_t* pool, void* object);

/**
 * @brief 扩容对象池。
 *
 * @param pool 对象池指针。
 * @param add_count 添加的对象数量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError object_pool_expand(object_pool_t* pool, size_t add_count);

/**
 * @brief 获取空闲对象数量。
 *
 * @param pool 对象池指针。
 * @return size_t 空闲对象数量。
 */
NSERVER_API size_t object_pool_get_free_count(const object_pool_t* pool);

/**
 * @brief 获取已用对象数量。
 *
 * @param pool 对象池指针。
 * @return size_t 已用对象数量。
 */
NSERVER_API size_t object_pool_get_used_count(const object_pool_t* pool);

#ifdef __cplusplus
}
#endif

#endif
