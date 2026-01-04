/**
 * @file method_info.h
 * @brief 方法信息模块，提供方法信息支持。
 */

#ifndef METHOD_INFO_H
#define METHOD_INFO_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 方法函数类型。
 *
 * @param obj 对象指针。
 * @param ... 参数。
 * @return void* 返回值。
 */
typedef void* (*method_func_t)(void* obj, ...);

/**
 * @brief 方法信息结构体。
 */
typedef struct method_info {
    char name[64];
    method_func_t func;
    size_t param_count;
} method_info_t;

/**
 * @brief 创建方法信息。
 *
 * @param name 方法名称。
 * @param func 方法函数。
 * @param param_count 参数数量。
 * @return method_info_t* 方法信息指针，失败返回NULL。
 */
NSERVER_API method_info_t* method_info_create(const char* name, method_func_t func, 
                                            size_t param_count);

/**
 * @brief 销毁方法信息。
 *
 * @param info 方法信息指针。
 */
NSERVER_API void method_info_destroy(method_info_t* info);

/**
 * @brief 调用方法。
 *
 * @param info 方法信息指针。
 * @param obj 对象指针。
 * @param ... 参数。
 * @return void* 返回值。
 */
NSERVER_API void* method_info_call(method_info_t* info, void* obj, ...);

#ifdef __cplusplus
}
#endif

#endif
