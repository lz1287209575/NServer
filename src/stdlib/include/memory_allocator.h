/**
 * @file memory_allocator.h
 * @brief 内存分配器抽象接口。
 */

#ifndef MEMORY_ALLOCATOR_H
#define MEMORY_ALLOCATOR_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 内存分配器不透明结构体。
 */
typedef struct memory_allocator memory_allocator_t;

/**
 * @brief 内存分配函数指针类型。
 *
 * @param allocator 内存分配器指针。
 * @param size 分配大小。
 * @param alignment 对齐要求。
 * @return void* 分配的内存指针。
 */
typedef void* (*alloc_func_t)(memory_allocator_t* allocator, size_t size, size_t alignment);

/**
 * @brief 内存释放函数指针类型。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 要释放的内存指针。
 */
typedef void (*free_func_t)(memory_allocator_t* allocator, void* ptr);

/**
 * @brief 内存重新分配函数指针类型。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 原内存指针。
 * @param new_size 新大小。
 * @param alignment 对齐要求。
 * @return void* 重新分配的内存指针。
 */
typedef void* (*realloc_func_t)(memory_allocator_t* allocator, void* ptr, size_t new_size, size_t alignment);

/**
 * @brief 内存分配器重置函数指针类型。
 *
 * @param allocator 内存分配器指针。
 */
typedef void (*reset_func_t)(memory_allocator_t* allocator);

/**
 * @brief 内存分配器销毁函数指针类型。
 *
 * @param allocator 内存分配器指针。
 */
typedef void (*destroy_func_t)(memory_allocator_t* allocator);

/**
 * @brief 内存分配器虚函数表结构体。
 *
 * 定义了内存分配器的所有操作函数。
 */
typedef struct {
    alloc_func_t alloc;       // 分配函数
    free_func_t free;        // 释放函数
    realloc_func_t realloc;  // 重新分配函数
    reset_func_t reset;      // 重置函数
    destroy_func_t destroy;  // 销毁函数
    void* user_data;         // 用户自定义数据
} allocator_vtable_t;

/**
 * @brief 内存分配器结构体。
 *
 * 实现内存分配器的抽象接口，支持多种内存分配策略。
 */
struct memory_allocator {
    const allocator_vtable_t* vtable;  // 虚函数表
    void* user_data;                    // 用户自定义数据
    size_t total_allocated;             // 总分配字节数
    size_t allocation_count;            // 分配次数
};

/**
 * @brief 创建内存分配器。
 *
 * @param vtable 虚函数表指针。
 * @param user_data 用户自定义数据。
 * @return memory_allocator_t* 内存分配器指针，失败返回 NULL。
 */
NSERVER_API memory_allocator_t* memory_allocator_create(const allocator_vtable_t* vtable, void* user_data);

/**
 * @brief 销毁内存分配器。
 *
 * @param allocator 内存分配器指针。
 */
NSERVER_API void memory_allocator_destroy(memory_allocator_t* allocator);

/**
 * @brief 分配内存。
 *
 * @param allocator 内存分配器指针。
 * @param size 分配大小。
 * @param alignment 对齐要求。
 * @return void* 分配的内存指针，失败返回 NULL。
 */
NSERVER_API void* memory_allocator_alloc(memory_allocator_t* allocator, size_t size, size_t alignment);

/**
 * @brief 释放内存。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 要释放的内存指针。
 */
NSERVER_API void memory_allocator_free(memory_allocator_t* allocator, void* ptr);

/**
 * @brief 重新分配内存。
 *
 * @param allocator 内存分配器指针。
 * @param ptr 原内存指针。
 * @param new_size 新大小。
 * @param alignment 对齐要求。
 * @return void* 重新分配的内存指针，失败返回 NULL。
 */
NSERVER_API void* memory_allocator_realloc(memory_allocator_t* allocator, void* ptr, size_t new_size, size_t alignment);

/**
 * @brief 重置内存分配器。
 *
 * 释放所有已分配的内存，但不销毁分配器本身。
 *
 * @param allocator 内存分配器指针。
 */
NSERVER_API void memory_allocator_reset(memory_allocator_t* allocator);

/**
 * @brief 获取已分配的总字节数。
 *
 * @param allocator 内存分配器指针。
 * @return size_t 已分配的总字节数。
 */
NSERVER_API size_t memory_allocator_get_allocated(const memory_allocator_t* allocator);

/**
 * @brief 获取分配次数。
 *
 * @param allocator 内存分配器指针。
 * @return size_t 分配次数。
 */
NSERVER_API size_t memory_allocator_get_count(const memory_allocator_t* allocator);

#ifdef __cplusplus
}
#endif

#endif
