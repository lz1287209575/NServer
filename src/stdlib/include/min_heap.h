/**
 * @file min_heap.h
 * @brief 最小堆模块，提供最小堆实现。
 */

#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 最小堆结构体。
 */
typedef struct min_heap {
    void** data;
    size_t size;
    size_t capacity;
    size_t element_size;
    int (*compare)(const void*, const void*);
} min_heap_t;

/**
 * @brief 创建最小堆。
 *
 * @param element_size 元素大小。
 * @param initial_capacity 初始容量。
 * @param compare 比较函数。
 * @return min_heap_t* 堆指针，失败返回NULL。
 */
NSERVER_API min_heap_t* min_heap_create(size_t element_size, size_t initial_capacity, 
                                         int (*compare)(const void*, const void*));

/**
 * @brief 销毁最小堆。
 *
 * @param heap 堆指针。
 */
NSERVER_API void min_heap_destroy(min_heap_t* heap);

/**
 * @brief 入堆。
 *
 * @param heap 堆指针。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError min_heap_push(min_heap_t* heap, void* element);

/**
 * @brief 出堆。
 *
 * @param heap 堆指针。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError min_heap_pop(min_heap_t* heap, void* element);

/**
 * @brief 获取堆顶元素。
 *
 * @param heap 堆指针。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError min_heap_peek(const min_heap_t* heap, void* element);

/**
 * @brief 判断堆是否为空。
 *
 * @param heap 堆指针。
 * @return bool 是否为空。
 */
NSERVER_API bool min_heap_is_empty(const min_heap_t* heap);

/**
 * @brief 获取堆大小。
 *
 * @param heap 堆指针。
 * @return size_t 堆大小。
 */
NSERVER_API size_t min_heap_size(const min_heap_t* heap);

/**
 * @brief 获取堆容量。
 *
 * @param heap 堆指针。
 * @return size_t 堆容量。
 */
NSERVER_API size_t min_heap_capacity(const min_heap_t* heap);

/**
 * @brief 清空堆。
 *
 * @param heap 堆指针。
 */
NSERVER_API void min_heap_clear(min_heap_t* heap);

#ifdef __cplusplus
}
#endif

#endif
