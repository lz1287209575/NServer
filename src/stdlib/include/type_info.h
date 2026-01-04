/**
 * @file type_info.h
 * @brief 类型信息模块，提供类型信息支持。
 */

#ifndef TYPE_INFO_H
#define TYPE_INFO_H

#include "common.h"
#include "field_info.h"
#include "method_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 类型信息结构体。
 */
typedef struct type_info {
    char name[64];
    size_t size;
    field_info_t** fields;
    size_t field_count;
    method_info_t** methods;
    size_t method_count;
} type_info_t;

/**
 * @brief 创建类型信息。
 *
 * @param name 类型名称。
 * @param size 类型大小。
 * @return type_info_t* 类型信息指针，失败返回NULL。
 */
NSERVER_API type_info_t* type_info_create(const char* name, size_t size);

/**
 * @brief 销毁类型信息。
 *
 * @param info 类型信息指针。
 */
NSERVER_API void type_info_destroy(type_info_t* info);

/**
 * @brief 添加字段信息。
 *
 * @param info 类型信息指针。
 * @param field 字段信息指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError type_info_add_field(type_info_t* info, field_info_t* field);

/**
 * @brief 添加方法信息。
 *
 * @param info 类型信息指针。
 * @param method 方法信息指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError type_info_add_method(type_info_t* info, method_info_t* method);

/**
 * @brief 获取字段信息。
 *
 * @param info 类型信息指针。
 * @param name 字段名称。
 * @return field_info_t* 字段信息指针，失败返回NULL。
 */
NSERVER_API field_info_t* type_info_get_field(type_info_t* info, const char* name);

/**
 * @brief 获取方法信息。
 *
 * @param info 类型信息指针。
 * @param name 方法名称。
 * @return method_info_t* 方法信息指针，失败返回NULL。
 */
NSERVER_API method_info_t* type_info_get_method(type_info_t* info, const char* name);

#ifdef __cplusplus
}
#endif

#endif
