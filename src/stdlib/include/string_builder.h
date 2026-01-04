/**
 * @file string_builder.h
 * @brief 字符串构建器模块，提供高效的字符串构建器实现。
 */

#ifndef STRING_BUILDER_H
#define STRING_BUILDER_H

#include "common.h"
#include "error_codes.h"
#include "nstring.h"
#include "string_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 字符串构建器结构体。
 */
typedef struct string_builder {
    char* buffer;
    uint64_t capacity;
    uint64_t length;
} string_builder_t;

/**
 * @brief 创建字符串构建器（指定初始容量）。
 *
 * @param initial_capacity 初始容量。
 * @return string_builder_t* 构建器指针，失败返回NULL。
 */
NSERVER_API string_builder_t* string_builder_create(uint64_t initial_capacity);

/**
 * @brief 创建字符串构建器（默认初始容量）。
 *
 * @return string_builder_t* 构建器指针，失败返回NULL。
 */
NSERVER_API string_builder_t* string_builder_create_default(void);

/**
 * @brief 销毁字符串构建器。
 *
 * @param builder 构建器指针。
 */
NSERVER_API void string_builder_destroy(string_builder_t* builder);

/**
 * @brief 获取当前长度。
 *
 * @param builder 构建器指针。
 * @return uint64_t 长度。
 */
NSERVER_API uint64_t string_builder_length(const string_builder_t* builder);

/**
 * @brief 获取当前容量。
 *
 * @param builder 构建器指针。
 * @return uint64_t 容量。
 */
NSERVER_API uint64_t string_builder_capacity(const string_builder_t* builder);

/**
 * @brief 判断是否为空。
 *
 * @param builder 构建器指针。
 * @return bool 是否为空。
 */
NSERVER_API bool string_builder_is_empty(const string_builder_t* builder);

/**
 * @brief 清空内容（保留容量）。
 *
 * @param builder 构建器指针。
 */
NSERVER_API void string_builder_clear(string_builder_t* builder);

/**
 * @brief 清空内容并释放多余内存。
 *
 * @param builder 构建器指针。
 */
NSERVER_API void string_builder_shrink_to_fit(string_builder_t* builder);

/**
 * @brief 追加C字符串。
 *
 * @param builder 构建器指针。
 * @param cstr C字符串指针。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_cstr(string_builder_t* builder, const char* cstr);

/**
 * @brief 追加字符。
 *
 * @param builder 构建器指针。
 * @param c 字符。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_char(string_builder_t* builder, char c);

/**
 * @brief 追加字符串。
 *
 * @param builder 构建器指针。
 * @param str 字符串指针。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_string(string_builder_t* builder, const nstring_t* str);

/**
 * @brief 追加字符串视图。
 *
 * @param builder 构建器指针。
 * @param view 字符串视图指针。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_view(string_builder_t* builder, const string_view_t* view);

/**
 * @brief 追加字节数组。
 *
 * @param builder 构建器指针。
 * @param bytes 字节数组指针。
 * @param length 长度。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_bytes(string_builder_t* builder, const char* bytes, uint64_t length);

/**
 * @brief 追加整数。
 *
 * @param builder 构建器指针。
 * @param value 整数值。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_int(string_builder_t* builder, int value);

/**
 * @brief 追加无符号整数。
 *
 * @param builder 构建器指针。
 * @param value 无符号整数值。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_uint(string_builder_t* builder, uint64_t value);

/**
 * @brief 追加浮点数。
 *
 * @param builder 构建器指针。
 * @param value 浮点数值。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_double(string_builder_t* builder, double value);

/**
 * @brief 追加布尔值。
 *
 * @param builder 构建器指针。
 * @param value 布尔值。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_bool(string_builder_t* builder, bool value);

/**
 * @brief 追加格式化字符串（printf风格）。
 *
 * @param builder 构建器指针。
 * @param format 格式化字符串。
 * @param ... 参数。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_format(string_builder_t* builder, const char* format, ...);

/**
 * @brief 追加格式化字符串（va_list版本）。
 *
 * @param builder 构建器指针。
 * @param format 格式化字符串。
 * @param args 参数列表。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_append_format_v(string_builder_t* builder, const char* format, va_list args);

/**
 * @brief 在指定位置插入C字符串。
 *
 * @param builder 构建器指针。
 * @param pos 位置。
 * @param cstr C字符串指针。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_insert_cstr(string_builder_t* builder, uint64_t pos, const char* cstr);

/**
 * @brief 在指定位置插入字符。
 *
 * @param builder 构建器指针。
 * @param pos 位置。
 * @param c 字符。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_insert_char(string_builder_t* builder, uint64_t pos, char c);

/**
 * @brief 删除指定范围的字符。
 *
 * @param builder 构建器指针。
 * @param start 开始位置。
 * @param length 长度。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_remove_range(string_builder_t* builder, uint64_t start, uint64_t length);

/**
 * @brief 删除末尾的字符。
 *
 * @param builder 构建器指针。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_remove_last(string_builder_t* builder);

/**
 * @brief 删除前缀。
 *
 * @param builder 构建器指针。
 * @param prefix 前缀。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_remove_prefix(string_builder_t* builder, const char* prefix);

/**
 * @brief 删除后缀。
 *
 * @param builder 构建器指针。
 * @param suffix 后缀。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_remove_suffix(string_builder_t* builder, const char* suffix);

/**
 * @brief 替换子串。
 *
 * @param builder 构建器指针。
 * @param start 开始位置。
 * @param length 长度。
 * @param replacement 替换字符串。
 * @return string_builder_t* 构建器指针。
 */
NSERVER_API string_builder_t* string_builder_replace_range(string_builder_t* builder, uint64_t start, uint64_t length, const char* replacement);

/**
 * @brief 转换为C字符串（必须以\0结尾）。
 *
 * @param builder 构建器指针。
 * @return const char* C字符串指针。
 */
NSERVER_API const char* string_builder_cstr(string_builder_t* builder);

/**
 * @brief 转换为字符串（转移所有权）。
 *
 * @param builder 构建器指针。
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* string_builder_to_string(string_builder_t* builder);

/**
 * @brief 复制为字符串（保留builder）。
 *
 * @param builder 构建器指针。
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* string_builder_to_string_copy(const string_builder_t* builder);

/**
 * @brief 复制内容到缓冲区。
 *
 * @param builder 构建器指针。
 * @param buffer 缓冲区指针。
 * @param buffer_size 缓冲区大小。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int string_builder_copy_to_buffer(const string_builder_t* builder, char* buffer, uint64_t buffer_size);

/**
 * @brief 确保容量。
 *
 * @param builder 构建器指针。
 * @param required_capacity 需要的容量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_builder_ensure_capacity(string_builder_t* builder, uint64_t required_capacity);

/**
 * @brief 预留容量。
 *
 * @param builder 构建器指针。
 * @param new_capacity 新容量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_builder_reserve(string_builder_t* builder, uint64_t new_capacity);

/**
 * @brief 收缩到合适容量。
 *
 * @param builder 构建器指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_builder_shrink(string_builder_t* builder);

#ifdef __cplusplus
}
#endif

#endif
