/**
 * @file virtual_table.h
 * @brief 虚表模块，提供虚表支持。
 */

#ifndef VIRTUAL_TABLE_H
#define VIRTUAL_TABLE_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 虚函数类型。
 *
 * @param obj 对象指针。
 * @param ... 参数。
 * @return void* 返回值。
 */
typedef void* (*virtual_func_t)(void* obj, ...);

/**
 * @brief 虚表结构体。
 */
typedef struct virtual_table {
    virtual_func_t vfuncs[64];
    size_t vfunc_count;
} virtual_table_t;

/**
 * @brief 创建虚表。
 *
 * @return virtual_table_t* 虚表指针，失败返回NULL。
 */
NSERVER_API virtual_table_t* virtual_table_create(void);

/**
 * @brief 销毁虚表。
 *
 * @param vtable 虚表指针。
 */
NSERVER_API void virtual_table_destroy(virtual_table_t* vtable);

/**
 * @brief 添加虚函数。
 *
 * @param vtable 虚表指针。
 * @param func 虚函数。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError virtual_table_add_func(virtual_table_t* vtable, virtual_func_t func);

/**
 * @brief 调用虚函数。
 *
 * @param vtable 虚表指针。
 * @param index 索引。
 * @param obj 对象指针。
 * @param ... 参数。
 * @return void* 返回值。
 */
NSERVER_API void* virtual_table_call(virtual_table_t* vtable, size_t index, void* obj, ...);

#ifdef __cplusplus
}
#endif

#endif
