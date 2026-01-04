/**
 * @file memory_pool.h
 * @brief 内存池，用于高效分配固定大小的内存块。
 */

#ifndef MEMORY_POOL_H
#define MEMORY_POOL_H

#include "memory_allocator.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 内存池结构体。
 *
 * 用于预分配固定大小的内存块，提高频繁分配释放的性能。
 */
typedef struct {
    memory_allocator_t base;  // 基础内存分配器接口
    void* blocks;            // 内存块指针
    void* free_list;         // 空闲链表
    size_t block_size;       // 每个块的大小
    size_t block_count;      // 块的总数
    size_t used_blocks;      // 已使用的块数
} memory_pool_t;

/**
 * @brief 创建内存池。
 *
 * @param block_size 每个块的大小。
 * @param block_count 块的总数。
 * @return memory_pool_t* 内存池指针，失败返回 NULL。
 */
NSERVER_API memory_pool_t* memory_pool_create(size_t block_size, size_t block_count);

/**
 * @brief 销毁内存池。
 *
 * @param allocator 内存分配器指针。
 */
NSERVER_API void memory_pool_destroy(memory_allocator_t* allocator);

/**
 * @brief 从内存池分配内存。
 *
 * @param allocator 内存分配器指针。
 * @param size 分配大小。
 * @param alignment 对齐要求。
 * @return void* 分配的内存指针，失败返回 NULL。
 */
NSERVER_API void* memory_pool_alloc(memory_allocator_t* allocator, size_t size, size_t alignment);

/**
 * @brief 释放内存到内存池。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 要释放的内存指针。
 */
NSERVER_API void memory_pool_free(memory_allocator_t* allocator, void* ptr);

/**
 * @brief 获取已使用的块数。
 *
 * @param pool 内存池指针。
 * @return size_t 已使用的块数。
 */
NSERVER_API size_t memory_pool_get_used(const memory_pool_t* pool);

/**
 * @brief 获取可用的块数。
 *
 * @param pool 内存池指针。
 * @return size_t 可用的块数。
 */
NSERVER_API size_t memory_pool_get_available(const memory_pool_t* pool);

/**
 * @brief 获取块的大小。
 *
 * @param pool 内存池指针。
 * @return size_t 块的大小。
 */
NSERVER_API size_t memory_pool_get_block_size(const memory_pool_t* pool);

/**
 * @brief 获取块的总数。
 *
 * @param pool 内存池指针。
 * @return size_t 块的总数。
 */
NSERVER_API size_t memory_pool_get_block_count(const memory_pool_t* pool);

/**
 * @brief 检查内存池是否为空。
 *
 * @param pool 内存池指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool memory_pool_is_empty(const memory_pool_t* pool);

/**
 * @brief 检查内存池是否已满。
 *
 * @param pool 内存池指针。
 * @return bool 如果已满返回 true，否则返回 false。
 */
NSERVER_API bool memory_pool_is_full(const memory_pool_t* pool);

/**
 * @brief 重置内存池。
 *
 * 将所有块标记为可用，但不释放内存。
 *
 * @param pool 内存池指针。
 */
NSERVER_API void memory_pool_reset(memory_pool_t* pool);

#ifdef __cplusplus
}
#endif

#endif
