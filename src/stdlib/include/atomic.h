/**
 * @file atomic.h
 * @brief 原子操作，用于无锁编程。
 */

#ifndef ATOMIC_H
#define ATOMIC_H

#include "common.h"
#include <stdatomic.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 32 位原子整数结构体。
 *
 * 用于线程安全的 32 位整数操作。
 */
typedef struct {
    _Atomic int32_t value;  // 原子值
} atomic_int32_t;

/**
 * @brief 64 位原子整数结构体。
 *
 * 用于线程安全的 64 位整数操作。
 */
typedef struct {
    _Atomic int64_t value;  // 原子值
} atomic_int64_t;

/**
 * @brief 原子指针结构体。
 *
 * 用于线程安全的指针操作。
 */
typedef struct {
    _Atomic uintptr_t ptr;  // 原子指针
} atomic_ptr_t;

/**
 * @brief 原子整数类型定义（默认为32位）。
 */
typedef atomic_int32_t atomic_int_t;

/**
 * @brief 初始化 32 位原子整数。
 *
 * @param a 原子整数指针。
 * @param value 初始值。
 */
NSERVER_API void atomic_int32_init(atomic_int32_t* a, int32_t value);

/**
 * @brief 初始化 64 位原子整数。
 *
 * @param a 原子整数指针。
 * @param value 初始值。
 */
NSERVER_API void atomic_int64_init(atomic_int64_t* a, int64_t value);

/**
 * @brief 初始化原子指针。
 *
 * @param a 原子指针。
 * @param ptr 初始指针值。
 */
NSERVER_API void atomic_ptr_init(atomic_ptr_t* a, void* ptr);

/**
 * @brief 读取 32 位原子整数的值。
 *
 * @param a 原子整数指针。
 * @return int32_t 读取的值。
 */
NSERVER_API int32_t atomic_int32_load(const atomic_int32_t* a);

/**
 * @brief 读取 64 位原子整数的值。
 *
 * @param a 原子整数指针。
 * @return int64_t 读取的值。
 */
NSERVER_API int64_t atomic_int64_load(const atomic_int64_t* a);

/**
 * @brief 读取原子指针的值。
 *
 * @param a 原子指针。
 * @return void* 读取的指针值。
 */
NSERVER_API void* atomic_ptr_load(const atomic_ptr_t* a);

/**
 * @brief 存储值到 32 位原子整数。
 *
 * @param a 原子整数指针。
 * @param value 要存储的值。
 */
NSERVER_API void atomic_int32_store(atomic_int32_t* a, int32_t value);

/**
 * @brief 存储值到 64 位原子整数。
 *
 * @param a 原子整数指针。
 * @param value 要存储的值。
 */
NSERVER_API void atomic_int64_store(atomic_int64_t* a, int64_t value);

/**
 * @brief 存储指针到原子指针。
 *
 * @param a 原子指针。
 * @param ptr 要存储的指针。
 */
NSERVER_API void atomic_ptr_store(atomic_ptr_t* a, void* ptr);

/**
 * @brief 原子加法（返回原值）。
 *
 * @param a 原子整数指针。
 * @param delta 要加的值。
 * @return int32_t 加法前的值。
 */
NSERVER_API int32_t atomic_int32_fetch_add(atomic_int32_t* a, int32_t delta);

/**
 * @brief 原子加法（返回原值）。
 *
 * @param a 原子整数指针。
 * @param delta 要加的值。
 * @return int64_t 加法前的值。
 */
NSERVER_API int64_t atomic_int64_fetch_add(atomic_int64_t* a, int64_t delta);

/**
 * @brief 原子减法（返回原值）。
 *
 * @param a 原子整数指针。
 * @param delta 要减的值。
 * @return int32_t 减法前的值。
 */
NSERVER_API int32_t atomic_int32_fetch_sub(atomic_int32_t* a, int32_t delta);

/**
 * @brief 原子减法（返回原值）。
 *
 * @param a 原子整数指针。
 * @param delta 要减的值。
 * @return int64_t 减法前的值。
 */
NSERVER_API int64_t atomic_int64_fetch_sub(atomic_int64_t* a, int64_t delta);

/**
 * @brief 原子加法（返回新值）。
 *
 * @param a 原子整数指针。
 * @param delta 要加的值。
 * @return int32_t 加法后的值。
 */
NSERVER_API int32_t atomic_int32_add_fetch(atomic_int32_t* a, int32_t delta);

/**
 * @brief 原子加法（返回新值）。
 *
 * @param a 原子整数指针。
 * @param delta 要加的值。
 * @return int64_t 加法后的值。
 */
NSERVER_API int64_t atomic_int64_add_fetch(atomic_int64_t* a, int64_t delta);

/**
 * @brief 原子减法（返回新值）。
 *
 * @param a 原子整数指针。
 * @param delta 要减的值。
 * @return int32_t 减法后的值。
 */
NSERVER_API int32_t atomic_int32_sub_fetch(atomic_int32_t* a, int32_t delta);

/**
 * @brief 原子减法（返回新值）。
 *
 * @param a 原子整数指针。
 * @param delta 要减的值。
 * @return int64_t 减法后的值。
 */
NSERVER_API int64_t atomic_int64_sub_fetch(atomic_int64_t* a, int64_t delta);

/**
 * @brief 原子比较并交换（返回原值）。
 *
 * @param a 原子整数指针。
 * @param expected 期望值指针，用于接收原值。
 * @param desired 期望的新值。
 * @return int32_t 原值（通过 expected 参数返回）。
 */
NSERVER_API int32_t atomic_int32_compare_exchange(atomic_int32_t* a, int32_t* expected, int32_t desired);

/**
 * @brief 原子比较并交换（返回原值）。
 *
 * @param a 原子整数指针。
 * @param expected 期望值指针，用于接收原值。
 * @param desired 期望的新值。
 * @return int64_t 原值（通过 expected 参数返回）。
 */
NSERVER_API int64_t atomic_int64_compare_exchange(atomic_int64_t* a, int64_t* expected, int64_t desired);

/**
 * @brief 原子比较并交换指针（返回原值）。
 *
 * @param a 原子指针。
 * @param expected 期望指针指针，用于接收原值。
 * @param desired 期望的新指针。
 * @return void* 原指针（通过 expected 参数返回）。
 */
NSERVER_API void* atomic_ptr_compare_exchange(atomic_ptr_t* a, void** expected, void* desired);

/**
 * @brief 原子比较并交换（CAS）。
 *
 * @param a 原子整数指针。
 * @param expected 期望值。
 * @param desired 期望的新值。
 * @return bool 如果当前值等于期望值并成功交换返回 true，否则返回 false。
 */
NSERVER_API bool atomic_int32_cas(atomic_int32_t* a, int32_t expected, int32_t desired);

/**
 * @brief 原子比较并交换（CAS）。
 *
 * @param a 原子整数指针。
 * @param expected 期望值。
 * @param desired 期望的新值。
 * @return bool 如果当前值等于期望值并成功交换返回 true，否则返回 false。
 */
NSERVER_API bool atomic_int64_cas(atomic_int64_t* a, int64_t expected, int64_t desired);

/**
 * @brief 原子比较并交换指针（CAS）。
 *
 * @param a 原子指针。
 * @param expected 期望指针。
 * @param desired 期望的新指针。
 * @return bool 如果当前值等于期望值并成功交换返回 true，否则返回 false。
 */
NSERVER_API bool atomic_ptr_cas(atomic_ptr_t* a, void* expected, void* desired);

/**
 * @brief 获取内存栅栏（获取语义）。
 *
 * 确保后续的读操作不会被重排到当前操作之前。
 */
NSERVER_API void atomic_thread_fence_acquire(void);

/**
 * @brief 释放内存栅栏（释放语义）。
 *
 * 确保之前的写操作不会被重排到当前操作之后。
 */
NSERVER_API void atomic_thread_fence_release(void);

/**
 * @brief 完整内存栅栏。
 *
 * 确保所有内存操作不会被重排。
 */
NSERVER_API void atomic_thread_fence_full(void);

/**
 * @brief 初始化原子整数（atomic_int_t）。
 *
 * @param a 原子整数指针。
 * @param value 初始值。
 */
NSERVER_API void atomic_int_init(atomic_int_t* a, int value);

/**
 * @brief 原子递增（返回新值）。
 *
 * @param a 原子整数指针。
 * @return int 递增后的值。
 */
NSERVER_API int atomic_int_inc(atomic_int_t* a);

/**
 * @brief 原子递减（返回新值）。
 *
 * @param a 原子整数指针。
 * @return int 递减后的值（如果为1表示这是最后一个引用）。
 */
NSERVER_API int atomic_int_dec(atomic_int_t* a);

#ifdef __cplusplus
}
#endif

#endif
