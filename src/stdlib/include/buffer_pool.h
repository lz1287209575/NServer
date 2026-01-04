/**
 * @file buffer_pool.h
 * @brief 缓冲池模块，提供固定大小缓冲区的内存池。
 */

#ifndef BUFFER_POOL_H
#define BUFFER_POOL_H

#include "common.h"
#include "error_codes.h"
#include "mutex.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 缓冲区结构体。
 */
typedef struct buffer {
    void* data;
    size_t size;
    size_t used;
    bool in_use;
    struct buffer* next;
} buffer_t;

/**
 * @brief 缓冲池配置结构体。
 */
typedef struct buffer_pool_config {
    char name[64];
    size_t buffer_size;
    size_t initial_buffers;
    size_t max_buffers;
    bool thread_safe;
} buffer_pool_config_t;

/**
 * @brief 缓冲池结构体。
 */
typedef struct buffer_pool {
    char name[64];
    size_t buffer_size;
    size_t initial_buffers;
    size_t max_buffers;
    size_t current_buffers;
    buffer_t* buffers;
    buffer_t* free_list;
    uint64_t total_allocs;
    uint64_t total_frees;
    uint64_t peak_used;
    mutex_t mutex;
    bool thread_safe;
} buffer_pool_t;

/**
 * @brief 缓冲池统计信息。
 */
typedef struct buffer_pool_stats {
    char name[64];
    size_t buffer_size;
    size_t total_buffers;
    size_t used_buffers;
    size_t free_buffers;
    uint64_t total_allocs;
    uint64_t total_frees;
    uint64_t peak_used;
} buffer_pool_stats_t;

/**
 * @brief 创建缓冲池。
 *
 * @param buffer_size 缓冲区大小。
 * @param initial_buffers 初始缓冲区数量。
 * @return buffer_pool_t* 缓冲池指针，失败返回NULL。
 */
NSERVER_API buffer_pool_t* buffer_pool_create(size_t buffer_size, size_t initial_buffers);

/**
 * @brief 创建缓冲池（指定配置）。
 *
 * @param config 配置结构体指针。
 * @return buffer_pool_t* 缓冲池指针，失败返回NULL。
 */
NSERVER_API buffer_pool_t* buffer_pool_create_with_config(const buffer_pool_config_t* config);

/**
 * @brief 销毁缓冲池。
 *
 * @param pool 缓冲池指针。
 */
NSERVER_API void buffer_pool_destroy(buffer_pool_t* pool);

/**
 * @brief 获取缓冲区。
 *
 * @param pool 缓冲池指针。
 * @return buffer_t* 缓冲区指针，失败返回NULL。
 */
NSERVER_API buffer_t* buffer_pool_acquire(buffer_pool_t* pool);

/**
 * @brief 获取缓冲区（指定最小大小）。
 *
 * @param pool 缓冲池指针。
 * @param min_size 最小大小。
 * @return buffer_t* 缓冲区指针，失败返回NULL。
 */
NSERVER_API buffer_t* buffer_pool_acquire_min(buffer_pool_t* pool, size_t min_size);

/**
 * @brief 归还缓冲区。
 *
 * @param pool 缓冲池指针。
 * @param buffer 缓冲区指针。
 */
NSERVER_API void buffer_pool_release(buffer_pool_t* pool, buffer_t* buffer);

/**
 * @brief 扩容缓冲池。
 *
 * @param pool 缓冲池指针。
 * @param add_count 添加的缓冲区数量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError buffer_pool_expand(buffer_pool_t* pool, size_t add_count);

/**
 * @brief 缩容缓冲池。
 *
 * @param pool 缓冲池指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError buffer_pool_shrink(buffer_pool_t* pool);

/**
 * @brief 获取空闲缓冲区数量。
 *
 * @param pool 缓冲池指针。
 * @return size_t 空闲缓冲区数量。
 */
NSERVER_API size_t buffer_pool_get_free_count(const buffer_pool_t* pool);

/**
 * @brief 获取已用缓冲区数量。
 *
 * @param pool 缓冲池指针。
 * @return size_t 已用缓冲区数量。
 */
NSERVER_API size_t buffer_pool_get_used_count(const buffer_pool_t* pool);

/**
 * @brief 获取缓冲池统计信息。
 *
 * @param pool 缓冲池指针。
 * @param stats 统计信息结构体指针。
 * @return buffer_pool_stats_t 统计信息。
 */
NSERVER_API buffer_pool_stats_t buffer_pool_get_stats(const buffer_pool_t* pool);

/**
 * @brief 设置线程安全。
 *
 * @param pool 缓冲池指针。
 * @param safe 是否线程安全。
 */
NSERVER_API void buffer_pool_set_thread_safe(buffer_pool_t* pool, bool safe);

/**
 * @brief 获取线程安全状态。
 *
 * @param pool 缓冲池指针。
 * @return bool 是否线程安全。
 */
NSERVER_API bool buffer_pool_is_thread_safe(const buffer_pool_t* pool);

#ifdef __cplusplus
}
#endif

#endif
