/**
 * @file field_info.h
 * @brief 字段信息模块，提供字段信息支持。
 */

#ifndef FIELD_INFO_H
#define FIELD_INFO_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 字段类型枚举。
 */
typedef enum field_type {
    FIELD_TYPE_INT32,
    FIELD_TYPE_INT64,
    FIELD_TYPE_UINT32,
    FIELD_TYPE_UINT64,
    FIELD_TYPE_FLOAT,
    FIELD_TYPE_DOUBLE,
    FIELD_TYPE_STRING,
    FIELD_TYPE_BOOL
} field_type_t;

/**
 * @brief 字段信息结构体。
 */
typedef struct field_info {
    char name[64];
    field_type_t type;
    size_t offset;
    size_t size;
} field_info_t;

/**
 * @brief 创建字段信息。
 *
 * @param name 字段名称。
 * @param type 字段类型。
 * @param offset 偏移量。
 * @param size 大小。
 * @return field_info_t* 字段信息指针，失败返回NULL。
 */
NSERVER_API field_info_t* field_info_create(const char* name, field_type_t type, 
                                         size_t offset, size_t size);

/**
 * @brief 销毁字段信息。
 *
 * @param info 字段信息指针。
 */
NSERVER_API void field_info_destroy(field_info_t* info);

/**
 * @brief 获取字段名称。
 *
 * @param info 字段信息指针。
 * @return const char* 字段名称。
 */
NSERVER_API const char* field_info_get_name(const field_info_t* info);

/**
 * @brief 获取字段类型。
 *
 * @param info 字段信息指针。
 * @return field_type_t 字段类型。
 */
NSERVER_API field_type_t field_info_get_type(const field_info_t* info);

#ifdef __cplusplus
}
#endif

#endif
