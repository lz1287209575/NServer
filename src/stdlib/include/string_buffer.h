#ifndef STRING_BUFFER_H
#define STRING_BUFFER_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 字符串缓冲区结构体。
 *
 * 提供动态增长的字符串缓冲区，用于高效的字符串拼接操作。
 */
typedef struct {
  char *data;      // 字符串数据指针
  size_t length;   // 当前字符串长度
  size_t capacity; // 缓冲区容量
} string_buffer_t;

/**
 * @brief 创建字符串缓冲区。
 *
 * @param initial_capacity 初始容量。
 * @return string_buffer_t* 字符串缓冲区指针，失败返回 NULL。
 */
NSERVER_API string_buffer_t *string_buffer_create(size_t initial_capacity);

/**
 * @brief 销毁字符串缓冲区。
 *
 * @param buffer 字符串缓冲区指针。
 */
NSERVER_API void string_buffer_destroy(string_buffer_t *buffer);

/**
 * @brief 向缓冲区追加数据。
 *
 * @param buffer 字符串缓冲区指针。
 * @param str 要追加的数据。
 * @param len 数据长度。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_append(string_buffer_t *buffer,
                                              const char *str, size_t len);

/**
 * @brief 向缓冲区追加 C 字符串。
 *
 * @param buffer 字符串缓冲区指针。
 * @param cstr 以 null 结尾的 C 字符串。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_append_cstr(string_buffer_t *buffer,
                                                   const char *cstr);

/**
 * @brief 向缓冲区追加字符。
 *
 * @param buffer 字符串缓冲区指针。
 * @param c 要追加的字符。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_append_char(string_buffer_t *buffer,
                                                   char c);

/**
 * @brief 向缓冲区追加格式化字符串。
 *
 * @param buffer 字符串缓冲区指针。
 * @param format 格式化字符串。
 * @param ... 可变参数。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_append_format(string_buffer_t *buffer,
                                                     const char *format, ...);

/**
 * @brief 清空缓冲区。
 *
 * @param buffer 字符串缓冲区指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_clear(string_buffer_t *buffer);

/**
 * @brief 获取缓冲区数据指针。
 *
 * @param buffer 字符串缓冲区指针。
 * @return const char* 缓冲区数据指针。
 */
NSERVER_API const char *string_buffer_data(const string_buffer_t *buffer);

/**
 * @brief 获取缓冲区当前长度。
 *
 * @param buffer 字符串缓冲区指针。
 * @return size_t 当前长度。
 */
NSERVER_API size_t string_buffer_length(const string_buffer_t *buffer);

/**
 * @brief 将缓冲区内容转换为以 null 结尾的 C 字符串。
 *
 * @param buffer 字符串缓冲区指针。
 * @return char* 新分配的 C 字符串（必须由调用者释放），失败返回 NULL。
 */
NSERVER_API char *string_buffer_to_cstr(const string_buffer_t *buffer);

/**
 * @brief 预留缓冲区容量。
 *
 * @param buffer 字符串缓冲区指针。
 * @param new_capacity 新容量。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError string_buffer_reserve(string_buffer_t *buffer,
                                               size_t new_capacity);

#ifdef __cplusplus
}
#endif

#endif
