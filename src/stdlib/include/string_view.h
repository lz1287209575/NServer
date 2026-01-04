#ifndef STRING_VIEW_H
#define STRING_VIEW_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 非拥有式字符串视图结构体。
 *
 * 提供对现有字符串的视图而不拥有所有权。
 * 用于高效的字符串操作而无需复制。
 */
typedef struct {
  const char *data; // 指向字符串数据的指针（不以 null 结尾）
  size_t length;    // 字符串视图的长度
} string_view_t;

/**
 * @brief 从数据指针和长度创建字符串视图。
 *
 * @param data 指向字符串数据的指针。
 * @param length 字符串视图的长度。
 * @return string_view_t 创建的字符串视图。
 */
NSERVER_API string_view_t string_view_create(const char *data, size_t length);

/**
 * @brief 从以 null 结尾的 C 字符串创建字符串视图。
 *
 * @param cstr 以 null 结尾的 C 字符串。
 * @return string_view_t 创建的字符串视图。
 */
NSERVER_API string_view_t string_view_from_cstr(const char *cstr);

/**
 * @brief 检查两个字符串视图是否相等。
 *
 * @param a 指向第一个字符串视图的指针。
 * @param b 指向第二个字符串视图的指针。
 * @return bool 如果相等返回 true，否则返回 false。
 */
NSERVER_API bool string_view_equals(const string_view_t *a,
                                    const string_view_t *b);

/**
 * @brief 检查字符串视图是否以指定前缀开头。
 *
 * @param view 指向要检查的字符串视图的指针。
 * @param prefix 指向前缀字符串视图的指针。
 * @return bool 如果以前缀开头返回 true，否则返回 false。
 */
NSERVER_API bool string_view_starts_with(const string_view_t *view,
                                         const string_view_t *prefix);

/**
 * @brief 检查字符串视图是否以指定后缀结尾。
 *
 * @param view 指向要检查的字符串视图的指针。
 * @param suffix 指向后缀字符串视图的指针。
 * @return bool 如果以后缀结尾返回 true，否则返回 false。
 */
NSERVER_API bool string_view_ends_with(const string_view_t *view,
                                       const string_view_t *suffix);

/**
 * @brief 查找字符的第一次出现。
 *
 * @param view 指向要搜索的字符串视图的指针。
 * @param c 要查找的字符。
 * @return size_t 字符的索引，如果未找到返回 SIZE_MAX。
 */
NSERVER_API size_t string_view_find(const string_view_t *view, char c);

/**
 * @brief 查找字符的最后一次出现。
 *
 * @param view 指向要搜索的字符串视图的指针。
 * @param c 要查找的字符。
 * @return size_t 字符的索引，如果未找到返回 SIZE_MAX。
 */
NSERVER_API size_t string_view_rfind(const string_view_t *view, char c);

/**
 * @brief 创建子字符串视图。
 *
 * @param view 指向源字符串视图的指针。
 * @param start 起始索引。
 * @param length 子字符串的长度。
 * @return string_view_t 创建的子字符串视图。
 */
NSERVER_API string_view_t string_view_substring(const string_view_t *view,
                                                size_t start, size_t length);

/**
 * @brief 创建修剪后的字符串视图（移除前后空白字符）。
 *
 * @param view 指向要修剪的字符串视图的指针。
 * @return string_view_t 修剪后的字符串视图。
 */
NSERVER_API string_view_t string_view_trim(const string_view_t *view);

/**
 * @brief 检查字符串视图是否为空。
 *
 * @param view 指向要检查的字符串视图的指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool string_view_empty(const string_view_t *view);

/**
 * @brief 将字符串视图转换为以 null 结尾的 C 字符串。
 *
 * @param view 指向要转换的字符串视图的指针。
 * @return char* 新分配的 C 字符串（必须由调用者释放）。
 */
NSERVER_API char *string_view_tocstr(const string_view_t *view);

#ifdef __cplusplus
}
#endif

#endif
