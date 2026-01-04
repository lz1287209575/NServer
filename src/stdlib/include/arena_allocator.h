/**
 * @file arena_allocator.h
 * @brief 竞技分配器，用于快速分配和批量释放内存。
 */

#ifndef ARENA_ALLOCATOR_H
#define ARENA_ALLOCATOR_H

#include "memory_allocator.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 竞技分配器结构体。
 *
 * 使用线性分配策略，所有分配都在一个连续的内存块中，
 * 适合需要频繁分配但统一释放的场景，如每一帧临时内存。
 */
typedef struct {
    memory_allocator_t base;  // 基础内存分配器接口
    void* buffer;              // 内存缓冲区指针
    size_t size;               // 缓冲区总大小
    size_t offset;             // 当前分配偏移量
    size_t peak_used;          // 峰值内存使用量
} arena_allocator_t;

/**
 * @brief 创建竞技分配器。
 *
 * @param initial_size 初始缓冲区大小。
 * @return arena_allocator_t* 竞技分配器指针，失败返回 NULL。
 */
NSERVER_API arena_allocator_t* arena_allocator_create(size_t initial_size);

/**
 * @brief 销毁竞技分配器。
 *
 * @param allocator 内存分配器指针。
 */
NSERVER_API void arena_allocator_destroy(memory_allocator_t* allocator);

/**
 * @brief 从竞技分配器分配内存。
 *
 * @param allocator 内存分配器指针。
 * @param size 分配大小。
 * @param alignment 对齐要求。
 * @return void* 分配的内存指针，失败返回 NULL。
 */
NSERVER_API void* arena_allocator_alloc(memory_allocator_t* allocator, size_t size, size_t alignment);

/**
 * @brief 释放内存（竞技分配器不支持单独释放）。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 内存指针（忽略）。
 */
NSERVER_API void arena_allocator_free(memory_allocator_t* allocator, void* ptr);

/**
 * @brief 重置竞技分配器。
 *
 * 释放所有已分配的内存，重置偏移量到初始状态。
 *
 * @param allocator 内存分配器指针。
 */
NSERVER_API void arena_allocator_reset(memory_allocator_t* allocator);

/**
 * @brief 获取已使用的内存大小。
 *
 * @param arena 竞技分配器指针。
 * @return size_t 已使用的内存大小。
 */
NSERVER_API size_t arena_allocator_get_used(const arena_allocator_t* arena);

/**
 * @brief 获取可用的内存大小。
 *
 * @param arena 竞技分配器指针。
 * @return size_t 可用的内存大小。
 */
NSERVER_API size_t arena_allocator_get_available(const arena_allocator_t* arena);

/**
 * @brief 获取峰值内存使用量。
 *
 * @param arena 竞技分配器指针。
 * @return size_t 峰值内存使用量。
 */
NSERVER_API size_t arena_allocator_get_peak(const arena_allocator_t* arena);

/**
 * @brief 检查竞技分配器是否为空。
 *
 * @param arena 竞技分配器指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool arena_allocator_is_empty(const arena_allocator_t* arena);

/**
 * @brief 扩展竞技分配器的内存。
 *
 * @param arena 竞技分配器指针。
 * @param additional_size 要增加的内存大小。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError arena_allocator_grow(arena_allocator_t* arena, size_t additional_size);

#ifdef __cplusplus
}
#endif

#endif
