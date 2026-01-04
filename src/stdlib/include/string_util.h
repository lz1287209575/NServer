#ifndef STRING_H
#define STRING_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 复制字符串。
 *
 * @param str 要复制的字符串。
 * @return char* 新分配的字符串副本（必须由调用者释放），失败返回 NULL。
 */
NSERVER_API char *string_duplicate(const char *str);

/**
 * @brief 复制指定长度的字符串。
 *
 * @param str 要复制的字符串。
 * @param len 要复制的长度。
 * @return char* 新分配的字符串副本（必须由调用者释放），失败返回 NULL。
 */
NSERVER_API char *string_duplicate_n(const char *str, size_t len);

/**
 * @brief 比较两个字符串。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @return int 比较结果，小于 0 表示 str1 < str2，等于 0 表示相等，大于 0 表示
 * str1 > str2。
 */
NSERVER_API int string_compare(const char *str1, const char *str2);

/**
 * @brief 比较指定长度的两个字符串。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @param len 比较的长度。
 * @return int 比较结果，小于 0 表示 str1 < str2，等于 0 表示相等，大于 0 表示
 * str1 > str2。
 */
NSERVER_API int string_compare_n(const char *str1, const char *str2,
                                 size_t len);

/**
 * @brief 忽略大小写比较两个字符串。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @return int 比较结果，小于 0 表示 str1 < str2，等于 0 表示相等，大于 0 表示
 * str1 > str2。
 */
NSERVER_API int string_case_compare(const char *str1, const char *str2);

/**
 * @brief 忽略大小写比较指定长度的两个字符串。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @param len 比较的长度。
 * @return int 比较结果，小于 0 表示 str1 < str2，等于 0 表示相等，大于 0 表示
 * str1 > str2。
 */
NSERVER_API int string_case_compare_n(const char *str1, const char *str2,
                                      size_t len);

/**
 * @brief 获取字符串长度。
 *
 * @param str 字符串。
 * @return size_t 字符串长度。
 */
NSERVER_API size_t string_length(const char *str);

/**
 * @brief 检查字符串是否为空。
 *
 * @param str 字符串。
 * @return bool 如果为空或 NULL 返回 true，否则返回 false。
 */
NSERVER_API bool string_empty(const char *str);

/**
 * @brief 检查两个字符串是否相等。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @return bool 如果相等返回 true，否则返回 false。
 */
NSERVER_API bool string_equals(const char *str1, const char *str2);

/**
 * @brief 忽略大小写检查两个字符串是否相等。
 *
 * @param str1 第一个字符串。
 * @param str2 第二个字符串。
 * @return bool 如果相等返回 true，否则返回 false。
 */
NSERVER_API bool string_case_equals(const char *str1, const char *str2);

/**
 * @brief 复制字符串到目标缓冲区。
 *
 * @param dest 目标缓冲区。
 * @param src 源字符串。
 * @param dest_size 目标缓冲区大小。
 * @return char* 目标缓冲区指针。
 */
NSERVER_API char *string_copy(char *dest, const char *src, size_t dest_size);

/**
 * @brief 连接字符串到目标缓冲区。
 *
 * @param dest 目标缓冲区。
 * @param src 要追加的字符串。
 * @param dest_size 目标缓冲区大小。
 * @return char* 目标缓冲区指针。
 */
NSERVER_API char *string_concat(char *dest, const char *src, size_t dest_size);

/**
 * @brief 连接指定长度的字符串到目标缓冲区。
 *
 * @param dest 目标缓冲区。
 * @param src 要追加的字符串。
 * @param len 要追加的长度。
 * @param dest_size 目标缓冲区大小。
 * @return char* 目标缓冲区指针。
 */
NSERVER_API char *string_concat_n(char *dest, const char *src, size_t len,
                                  size_t dest_size);

/**
 * @brief 查找子字符串。
 *
 * @param str 要搜索的字符串。
 * @param substr 要查找的子字符串。
 * @return const char* 指向子字符串的指针，未找到返回 NULL。
 */
NSERVER_API const char *string_find(const char *str, const char *substr);

/**
 * @brief 查找字符的第一次出现。
 *
 * @param str 要搜索的字符串。
 * @param c 要查找的字符。
 * @return const char* 指向字符的指针，未找到返回 NULL。
 */
NSERVER_API const char *string_find_char(const char *str, char c);

/**
 * @brief 从后往前查找子字符串。
 *
 * @param str 要搜索的字符串。
 * @param substr 要查找的子字符串。
 * @return const char* 指向子字符串的指针，未找到返回 NULL。
 */
NSERVER_API const char *string_rfind(const char *str, const char *substr);

/**
 * @brief 从后往前查找字符。
 *
 * @param str 要搜索的字符串。
 * @param c 要查找的字符。
 * @return const char* 指向字符的指针，未找到返回 NULL。
 */
NSERVER_API const char *string_rfind_char(const char *str, char c);

/**
 * @brief 替换字符串中的所有指定字符。
 *
 * @param str 要修改的字符串。
 * @param old_char 要替换的字符。
 * @param new_char 替换成的字符。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_replace_char(char *str, char old_char, char new_char);

/**
 * @brief 将字符串转换为大写。
 *
 * @param str 要转换的字符串。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_to_upper(char *str);

/**
 * @brief 将字符串转换为小写。
 *
 * @param str 要转换的字符串。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_to_lower(char *str);

/**
 * @brief 修剪字符串（移除前后空白字符）。
 *
 * @param str 要修剪的字符串。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_trim(char *str);

/**
 * @brief 修剪字符串左侧（移除前导空白字符）。
 *
 * @param str 要修剪的字符串。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_trim_left(char *str);

/**
 * @brief 修剪字符串右侧（移除尾部空白字符）。
 *
 * @param str 要修剪的字符串。
 * @return char* 字符串指针（修改后的字符串）。
 */
NSERVER_API char *string_trim_right(char *str);

/**
 * @brief 获取子字符串。
 *
 * @param str 源字符串。
 * @param start 起始位置。
 * @param len 子字符串长度。
 * @return char* 新分配的子字符串（必须由调用者释放），失败返回 NULL。
 */
NSERVER_API char *string_substring(const char *str, size_t start, size_t len);

/**
 * @brief 使用分隔符连接多个字符串。
 *
 * @param strings 字符串数组。
 * @param count 字符串数量。
 * @param separator 分隔符。
 * @return char* 新分配的连接后的字符串（必须由调用者释放），失败返回 NULL。
 */
NSERVER_API char *string_join(const char **strings, size_t count,
                              const char *separator);

/**
 * @brief 检查字符串是否以指定前缀开头。
 *
 * @param str 要检查的字符串。
 * @param prefix 前缀。
 * @return bool 如果以前缀开头返回 true，否则返回 false。
 */
NSERVER_API bool string_starts_with(const char *str, const char *prefix);

/**
 * @brief 检查字符串是否以指定后缀结尾。
 *
 * @param str 要检查的字符串。
 * @param suffix 后缀。
 * @return bool 如果以后缀结尾返回 true，否则返回 false。
 */
NSERVER_API bool string_ends_with(const char *str, const char *suffix);

/**
 * @brief 将字符串转换为 long 类型。
 *
 * @param str 要转换的字符串。
 * @param base 进制（如 10 表示十进制）。
 * @return long 转换后的值。
 */
NSERVER_API long string_to_long(const char *str, int base);

/**
 * @brief 将字符串转换为 unsigned long 类型。
 *
 * @param str 要转换的字符串。
 * @param base 进制（如 10 表示十进制）。
 * @return unsigned long 转换后的值。
 */
NSERVER_API unsigned long string_to_ulong(const char *str, int base);

/**
 * @brief 将字符串转换为 double 类型。
 *
 * @param str 要转换的字符串。
 * @return double 转换后的值。
 */
NSERVER_API double string_to_double(const char *str);

/**
 * @brief 将字符串转换为 bool 类型。
 *
 * @param str 要转换的字符串。
 * @return bool 转换后的值。
 */
NSERVER_API bool string_to_bool(const char *str);

/**
 * @brief 将 long 类型转换为字符串。
 *
 * @param value 要转换的值。
 * @param buffer 缓冲区。
 * @param buffer_size 缓冲区大小。
 * @param base 进制（如 10 表示十进制）。
 * @return char* 缓冲区指针。
 */
NSERVER_API char *string_from_long(long value, char *buffer, size_t buffer_size,
                                   int base);

/**
 * @brief 将 unsigned long 类型转换为字符串。
 *
 * @param value 要转换的值。
 * @param buffer 缓冲区。
 * @param buffer_size 缓冲区大小。
 * @param base 进制（如 10 表示十进制）。
 * @return char* 缓冲区指针。
 */
NSERVER_API char *string_from_ulong(unsigned long value, char *buffer,
                                    size_t buffer_size, int base);

/**
 * @brief 将 double 类型转换为字符串。
 *
 * @param value 要转换的值。
 * @param buffer 缓冲区。
 * @param buffer_size 缓冲区大小。
 * @param precision 小数点后的精度。
 * @return char* 缓冲区指针。
 */
NSERVER_API char *string_from_double(double value, char *buffer,
                                     size_t buffer_size, int precision);

/**
 * @brief 使用分隔符分割字符串。
 *
 * @param str 要分割的字符串。
 * @param delimiter 分隔符。
 * @param count 接收分割后的子字符串数量。
 * @return char** 新分配的字符串数组（必须由 string_split_free 释放），失败返回
 * NULL。
 */
NSERVER_API char **string_split(const char *str, const char *delimiter,
                                size_t *count);

/**
 * @brief 释放分割后的字符串数组。
 *
 * @param tokens 字符串数组。
 * @param count 字符串数量。
 */
NSERVER_API void string_split_free(char **tokens, size_t count);

#ifdef __cplusplus
}
#endif

#endif
