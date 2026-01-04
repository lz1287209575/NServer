/**
 * @file nstring.h
 * @brief 字符串模块，提供线程安全的动态字符串实现。
 */

#ifndef NSTRING_H
#define NSTRING_H

#include "common.h"
#include "error_codes.h"
#include "string_view.h"
#include "atomic.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 字符串结构体。
 */
typedef struct nstring {
    char* data;
    uint64_t length;
    uint64_t capacity;
    atomic_int_t ref_count;
} nstring_t;

/**
 * @brief 创建空字符串。
 *
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_create(void);

/**
 * @brief 从C字符串创建字符串。
 *
 * @param cstr C字符串指针。
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_from_cstr(const char* cstr);

/**
 * @brief 从字节数组创建字符串。
 *
 * @param bytes 字节数组指针。
 * @param length 长度。
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_from_bytes(const char* bytes, uint64_t length);

/**
 * @brief 从格式化字符串创建字符串。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 * @return nstring_t* 字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_format(const char* format, ...);

/**
 * @brief 复制字符串。
 *
 * @param str 字符串指针。
 * @return nstring_t* 新字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_copy(const nstring_t* str);

/**
 * @brief 销毁字符串。
 *
 * @param str 字符串指针。
 */
NSERVER_API void nstring_destroy(nstring_t* str);

/**
 * @brief 获取字符串长度。
 *
 * @param str 字符串指针。
 * @return uint64_t 长度。
 */
NSERVER_API uint64_t nstring_length(const nstring_t* str);

/**
 * @brief 获取C字符串。
 *
 * @param str 字符串指针。
 * @return const char* C字符串指针。
 */
NSERVER_API const char* nstring_cstr(const nstring_t* str);

/**
 * @brief 判断字符串是否为空。
 *
 * @param str 字符串指针。
 * @return bool 是否为空。
 */
NSERVER_API bool nstring_is_empty(const nstring_t* str);

/**
 * @brief 比较字符串。
 *
 * @param str1 字符串指针1。
 * @param str2 字符串指针2。
 * @return int 小于0表示str1<str2，等于0表示相等，大于0表示str1>str2。
 */
NSERVER_API int nstring_compare(const nstring_t* str1, const nstring_t* str2);

/**
 * @brief 判断字符串是否相等。
 *
 * @param str1 字符串指针1。
 * @param str2 字符串指针2。
 * @return bool 是否相等。
 */
NSERVER_API bool nstring_equals(const nstring_t* str1, const nstring_t* str2);

/**
 * @brief 追加C字符串。
 *
 * @param str 字符串指针。
 * @param cstr C字符串指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_append_cstr(nstring_t* str, const char* cstr);

/**
 * @brief 追加字符串。
 *
 * @param str 字符串指针。
 * @param other 字符串指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_append_string(nstring_t* str, const nstring_t* other);

/**
 * @brief 追加字符。
 *
 * @param str 字符串指针。
 * @param c 字符。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_append_char(nstring_t* str, char c);

/**
 * @brief 格式化追加。
 *
 * @param str 字符串指针。
 * @param format 格式化字符串。
 * @param ... 参数。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_append_format(nstring_t* str, const char* format, ...);

/**
 * @brief 清空字符串。
 *
 * @param str 字符串指针。
 */
NSERVER_API void nstring_clear(nstring_t* str);

/**
 * @brief 截断字符串。
 *
 * @param str 字符串指针。
 * @param new_length 新长度。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_truncate(nstring_t* str, uint64_t new_length);

/**
 * @brief 查找子串。
 *
 * @param str 字符串指针。
 * @param substr 子串。
 * @return int64_t 位置，未找到返回-1。
 */
NSERVER_API int64_t nstring_find(const nstring_t* str, const char* substr);

/**
 * @brief 从后往前查找子串。
 *
 * @param str 字符串指针。
 * @param substr 子串。
 * @return int64_t 位置，未找到返回-1。
 */
NSERVER_API int64_t nstring_rfind(const nstring_t* str, const char* substr);

/**
 * @brief 查找字符。
 *
 * @param str 字符串指针。
 * @param c 字符。
 * @return int64_t 位置，未找到返回-1。
 */
NSERVER_API int64_t nstring_find_char(const nstring_t* str, char c);

/**
 * @brief 判断字符串是否包含子串。
 *
 * @param str 字符串指针。
 * @param substr 子串。
 * @return bool 是否包含。
 */
NSERVER_API bool nstring_contains(const nstring_t* str, const char* substr);

/**
 * @brief 替换子串（第一次出现）。
 *
 * @param str 字符串指针。
 * @param old_str 旧子串。
 * @param new_str 新子串。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_replace_first(nstring_t* str, const char* old_str, const char* new_str);

/**
 * @brief 替换所有子串。
 *
 * @param str 字符串指针。
 * @param old_str 旧子串。
 * @param new_str 新子串。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_replace_all(nstring_t* str, const char* old_str, const char* new_str);

/**
 * @brief 移除子串。
 *
 * @param str 字符串指针。
 * @param substr 子串。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_remove(nstring_t* str, const char* substr);

/**
 * @brief 提取子串。
 *
 * @param str 字符串指针。
 * @param start 开始位置。
 * @param length 长度。
 * @return nstring_t* 新字符串指针，失败返回NULL。
 */
NSERVER_API nstring_t* nstring_substring(const nstring_t* str, uint64_t start, uint64_t length);

/**
 * @brief 创建字符串视图（零拷贝）。
 *
 * @param str 字符串指针。
 * @param start 开始位置。
 * @param length 长度。
 * @return string_view_t 字符串视图。
 */
NSERVER_API string_view_t nstring_view(const nstring_t* str, uint64_t start, uint64_t length);

/**
 * @brief 创建完整视图。
 *
 * @param str 字符串指针。
 * @return string_view_t 字符串视图。
 */
NSERVER_API string_view_t nstring_view_full(const nstring_t* str);

/**
 * @brief 原子追加（线程安全）。
 *
 * @param str 字符串指针。
 * @param cstr C字符串指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_append_atomic(nstring_t* str, const char* cstr);

/**
 * @brief 原子赋值（线程安全）。
 *
 * @param str 字符串指针。
 * @param cstr C字符串指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError nstring_assign_atomic(nstring_t* str, const char* cstr);

/**
 * @brief 增加引用计数。
 *
 * @param str 字符串指针。
 */
NSERVER_API void nstring_ref(nstring_t* str);

/**
 * @brief 减少引用计数。
 *
 * @param str 字符串指针。
 */
NSERVER_API void nstring_unref(nstring_t* str);

#ifdef __cplusplus
}
#endif

#endif
