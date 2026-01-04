/**
 * @file array_list.h
 * @brief 动态数组列表，支持泛型和类型安全操作。
 *
 * 提供两种使用方式：
 * 1. 泛型版本（array_list_t）：使用 void* 和 element_size，适合动态类型
 * 2. 类型安全版本（宏模板）：为特定类型生成专用函数，类似 C++ 的 vector<T>
 */

#ifndef ARRAY_LIST_H
#define ARRAY_LIST_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 泛型数组列表结构体。
 *
 * 适用于需要存储任意类型的场景，使用 memcpy 来操作数据。
 */
typedef struct {
    void** data;            // 数据数组
    size_t size;            // 当前元素数量
    size_t capacity;        // 数组容量
    size_t element_size;    // 元素大小
} array_list_t;

/**
 * @brief 数组列表迭代器结构体。
 */
typedef struct {
    void* current;          // 当前元素指针
    size_t index;           // 当前索引
    array_list_t* list;     // 关联的列表
} array_list_iterator_t;

/* 泛型版本 API */

/**
 * @brief 创建数组列表。
 *
 * @param element_size 元素大小（字节）。
 * @param initial_capacity 初始容量。
 * @return array_list_t* 数组列表指针，失败返回 NULL。
 */
NSERVER_API array_list_t* array_list_create(size_t element_size, size_t initial_capacity);

/**
 * @brief 销毁数组列表。
 *
 * @param list 数组列表指针。
 */
NSERVER_API void array_list_destroy(array_list_t* list);

/**
 * @brief 向列表末尾添加元素。
 *
 * @param list 数组列表指针。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_push(array_list_t* list, void* element);

/**
 * @brief 从列表末尾弹出元素。
 *
 * @param list 数组列表指针。
 * @param element 接收元素的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_pop(array_list_t* list, void* element);

/**
 * @brief 获取指定索引的元素。
 *
 * @param list 数组列表指针。
 * @param index 索引。
 * @param element 接收元素的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_get(const array_list_t* list, size_t index, void* element);

/**
 * @brief 设置指定索引的元素。
 *
 * @param list 数组列表指针。
 * @param index 索引。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_set(array_list_t* list, size_t index, void* element);

/**
 * @brief 在指定位置插入元素。
 *
 * @param list 数组列表指针。
 * @param index 插入位置。
 * @param element 元素指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_insert(array_list_t* list, size_t index, void* element);

/**
 * @brief 删除指定位置的元素。
 *
 * @param list 数组列表指针。
 * @param index 索引。
 * @param element 接收被删除元素的缓冲区（可为 NULL）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_remove(array_list_t* list, size_t index, void* element);

/**
 * @brief 删除最后一个元素。
 *
 * @param list 数组列表指针。
 * @param element 接收被删除元素的缓冲区（可为 NULL）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_remove_last(array_list_t* list, void* element);

/**
 * @brief 清空列表。
 *
 * @param list 数组列表指针。
 */
NSERVER_API void array_list_clear(array_list_t* list);

/**
 * @brief 获取列表中的元素数量。
 *
 * @param list 数组列表指针。
 * @return size_t 元素数量。
 */
NSERVER_API size_t array_list_size(const array_list_t* list);

/**
 * @brief 获取列表容量。
 *
 * @param list 数组列表指针。
 * @return size_t 列表容量。
 */
NSERVER_API size_t array_list_capacity(const array_list_t* list);

/**
 * @brief 检查列表是否为空。
 *
 * @param list 数组列表指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool array_list_empty(const array_list_t* list);

/**
 * @brief 预留容量。
 *
 * @param list 数组列表指针。
 * @param new_capacity 新容量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_reserve(array_list_t* list, size_t new_capacity);

/**
 * @brief 调整列表大小。
 *
 * @param list 数组列表指针。
 * @param new_size 新大小。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_resize(array_list_t* list, size_t new_size);

/**
 * @brief 获取迭代器。
 *
 * @param list 数组列表指针。
 * @return array_list_iterator_t 迭代器。
 */
NSERVER_API array_list_iterator_t array_list_begin(array_list_t* list);

/**
 * @brief 检查迭代器是否还有下一个元素。
 *
 * @param it 迭代器指针。
 * @return bool 如果有下一个元素返回 true，否则返回 false。
 */
NSERVER_API bool array_list_has_next(array_list_iterator_t* it);

/**
 * @brief 获取下一个元素。
 *
 * @param it 迭代器指针。
 * @param element 接收元素的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError array_list_next(array_list_iterator_t* it, void* element);

/**
 * @brief 类型化数组列表宏模板。
 *
 * 使用示例：
 *   // 声明
 *   ARRAY_LIST_DECLARE(int, int_list)
 *   // 定义
 *   ARRAY_LIST_DEFINE(int, int_list)
 *
 *   int_list_t* list = int_list_create(16);
 *   int_list_push(list, 42);
 *   int value = int_list_get(list, 0);
 *   int_list_destroy(list);
 */

#define ARRAY_LIST_DECLARE(type, name) \
typedef struct { \
    type* data; \
    size_t size; \
    size_t capacity; \
} name##_t; \
\
typedef struct { \
    type* current; \
    size_t index; \
    name##_t* list; \
} name##_iterator_t; \
\
NSERVER_API name##_t* name##_create(size_t initial_capacity); \
NSERVER_API void name##_destroy(name##_t* list); \
\
NSERVER_API NServerError name##_push(name##_t* list, type element); \
NSERVER_API type name##_pop(name##_t* list); \
NSERVER_API type name##_get(const name##_t* list, size_t index); \
NSERVER_API void name##_set(name##_t* list, size_t index, type element); \
NSERVER_API NServerError name##_insert(name##_t* list, size_t index, type element); \
NSERVER_API type name##_remove(name##_t* list, size_t index); \
NSERVER_API type name##_remove_last(name##_t* list); \
NSERVER_API void name##_clear(name##_t* list); \
\
NSERVER_API size_t name##_size(const name##_t* list); \
NSERVER_API size_t name##_capacity(const name##_t* list); \
NSERVER_API bool name##_empty(const name##_t* list); \
NSERVER_API NServerError name##_reserve(name##_t* list, size_t new_capacity); \
NSERVER_API NServerError name##_resize(name##_t* list, size_t new_size); \
\
NSERVER_API name##_iterator_t name##_begin(name##_t* list); \
NSERVER_API bool name##_has_next(name##_iterator_t* it);     \
NSERVER_API type name##_next(name##_iterator_t* it);

/**
 * @brief 类型化数组列表宏模板。
 *
 * 使用示例：
 *   // 声明
 *   ARRAY_LIST_DECLARE(int, int_list)
 *   // 定义
 *   ARRAY_LIST_DEFINE(int, int_list)
 *
 *   int_list_t* list = int_list_create(16);
 *   int_list_push(list, 42);
 *   int value = int_list_get(list, 0);
 *   int_list_destroy(list);
 */

#define ARRAY_LIST_DEFINE(type, name) \
name##_t* name##_create(size_t initial_capacity) { \
    name##_t* list = (name##_t*)malloc(sizeof(name##_t)); \
    if (!list) return NULL; \
    \
    list->capacity = (initial_capacity > 0) ? initial_capacity : 16; \
    list->size = 0; \
    list->data = (type*)malloc(list->capacity * sizeof(type)); \
    \
    if (!list->data) { \
        free(list); \
        return NULL; \
    } \
    \
    return list; \
} \
\
void name##_destroy(name##_t* list) { \
    if (list) { \
        free(list->data); \
        free(list); \
    } \
} \
\
static NServerError name##_ensure_capacity(name##_t* list, size_t required) { \
    if (list->capacity >= required) return NSERVER_OK; \
    \
    size_t new_capacity = list->capacity; \
    while (new_capacity < required) { \
        new_capacity *= 2; \
    } \
    \
    type* new_data = (type*)realloc(list->data, new_capacity * sizeof(type)); \
    if (!new_data) return NSERVER_ERROR_OUT_OF_MEMORY; \
    \
    list->data = new_data; \
    list->capacity = new_capacity; \
    return NSERVER_OK; \
} \
\
NServerError name##_push(name##_t* list, type element) { \
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT; \
    \
    NServerError err = name##_ensure_capacity(list, list->size + 1); \
    if (err != NSERVER_OK) return err; \
    \
    list->data[list->size++] = element; \
    return NSERVER_OK; \
} \
\
type name##_pop(name##_t* list) { \
    return name##_remove_last(list); \
} \
\
type name##_get(const name##_t* list, size_t index) { \
    if (!list || index >= list->size) { \
        type zero = {0}; \
        return zero; \
    } \
    return list->data[index]; \
} \
\
void name##_set(name##_t* list, size_t index, type element) { \
    if (!list || index >= list->size) return; \
    list->data[index] = element; \
} \
\
NServerError name##_insert(name##_t* list, size_t index, type element) { \
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT; \
    if (index > list->size) return NSERVER_ERROR_INVALID_ARGUMENT; \
    \
    NServerError err = name##_ensure_capacity(list, list->size + 1); \
    if (err != NSERVER_OK) return err; \
    \
    if (index < list->size) { \
        memmove(&list->data[index + 1], &list->data[index], \
                (list->size - index) * sizeof(type)); \
    } \
    \
    list->data[index] = element; \
    list->size++; \
    \
    return NSERVER_OK; \
} \
\
type name##_remove(name##_t* list, size_t index) { \
    if (!list || index >= list->size) { \
        type zero = {0}; \
        return zero; \
    } \
    \
    type removed = list->data[index]; \
    \
    if (index < list->size - 1) { \
        memmove(&list->data[index], &list->data[index + 1], \
                (list->size - index - 1) * sizeof(type)); \
    } \
    \
    list->size--; \
    return removed; \
} \
\
type name##_remove_last(name##_t* list) { \
    if (!list || list->size == 0) { \
        type zero = {0}; \
        return zero; \
    } \
    return list->data[--list->size]; \
} \
\
void name##_clear(name##_t* list) { \
    if (list) { \
        list->size = 0; \
    } \
} \
\
size_t name##_size(const name##_t* list) { \
    return list ? list->size : 0; \
} \
\
size_t name##_capacity(const name##_t* list) { \
    return list ? list->capacity : 0; \
} \
\
bool name##_empty(const name##_t* list) { \
    return list ? list->size == 0 : true; \
} \
\
NServerError name##_reserve(name##_t* list, size_t new_capacity) { \
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT; \
    if (new_capacity <= list->capacity) return NSERVER_OK; \
    \
    type* new_data = (type*)realloc(list->data, new_capacity * sizeof(type)); \
    if (!new_data) return NSERVER_ERROR_OUT_OF_MEMORY; \
    \
    list->data = new_data; \
    list->capacity = new_capacity; \
    return NSERVER_OK; \
} \
\
NServerError name##_resize(name##_t* list, size_t new_size) { \
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT; \
    \
    NServerError err = name##_ensure_capacity(list, new_size); \
    if (err != NSERVER_OK) return err; \
    \
    if (new_size > list->size) { \
        memset(&list->data[list->size], 0, \
               (new_size - list->size) * sizeof(type)); \
    } \
    \
    list->size = new_size; \
    return NSERVER_OK; \
} \
\
name##_iterator_t name##_begin(name##_t* list) { \
    name##_iterator_t it; \
    it.list = list; \
    it.index = 0; \
    it.current = list ? &list->data[0] : NULL; \
    return it; \
} \
\
bool name##_has_next(name##_iterator_t* it) { \
    if (!it || !it->list) return false; \
    return it->index < it->list->size; \
} \
\
type name##_next(name##_iterator_t* it) { \
    if (!it || !it->list || it->index >= it->list->size) { \
        type zero = {0}; \
        return zero; \
    } \
    \
    return it->list->data[it->index++]; \
}

/**
 * @brief 预定义常用类型的数组列表。
 */

ARRAY_LIST_DECLARE(int, int_list)
ARRAY_LIST_DECLARE(int64_t, int64_list)
ARRAY_LIST_DECLARE(double, double_list)
ARRAY_LIST_DECLARE(void*, ptr_list)

#ifdef __cplusplus
}
#endif

#endif
