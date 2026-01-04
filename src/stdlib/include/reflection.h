/**
 * @file reflection.h
 * @brief 反射模块，提供反射功能。
 */

#ifndef REFLECTION_H
#define REFLECTION_H

#include "common.h"
#include "type_info.h"
#include "field_info.h"
#include "method_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 注册类型。
 *
 * @param info 类型信息指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError reflection_register_type(type_info_t* info);

/**
 * @brief 获取类型信息。
 *
 * @param name 类型名称。
 * @return type_info_t* 类型信息指针，失败返回NULL。
 */
NSERVER_API type_info_t* reflection_get_type(const char* name);

/**
 * @brief 获取字段值。
 *
 * @param obj 对象指针。
 * @param field 字段信息指针。
 * @param value 值指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError reflection_get_field_value(void* obj, field_info_t* field, void* value);

/**
 * @brief 设置字段值。
 *
 * @param obj 对象指针。
 * @param field 字段信息指针。
 * @param value 值指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError reflection_set_field_value(void* obj, field_info_t* field, void* value);

/**
 * @brief 调用方法。
 *
 * @param obj 对象指针。
 * @param method 方法信息指针。
 * @param ... 参数。
 * @return void* 返回值。
 */
NSERVER_API void* reflection_call_method(void* obj, method_info_t* method, ...);

#ifdef __cplusplus
}
#endif

#endif
