/**
 * @file byte_buffer.h
 * @brief 字节缓冲区模块，提供字节缓冲区实现（读写指针）。
 */

#ifndef BYTE_BUFFER_H
#define BYTE_BUFFER_H

#include "common.h"
#include "error_codes.h"
#include "string_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 字节缓冲区结构体。
 */
typedef struct byte_buffer {
    uint8_t* buffer;
    uint64_t capacity;
    uint64_t reader_index;
    uint64_t writer_index;
} byte_buffer_t;

/**
 * @brief 创建字节缓冲区。
 *
 * @param initial_capacity 初始容量。
 * @return byte_buffer_t* 字节缓冲区指针，失败返回NULL。
 */
NSERVER_API byte_buffer_t* byte_buffer_create(uint64_t initial_capacity);

/**
 * @brief 从字节数组创建字节缓冲区。
 *
 * @param bytes 字节数组指针。
 * @param length 长度。
 * @return byte_buffer_t* 字节缓冲区指针，失败返回NULL。
 */
NSERVER_API byte_buffer_t* byte_buffer_from_bytes(const uint8_t* bytes, uint64_t length);

/**
 * @brief 从字符串视图创建字节缓冲区。
 *
 * @param str 字符串视图指针。
 * @return byte_buffer_t* 字节缓冲区指针，失败返回NULL。
 */
NSERVER_API byte_buffer_t* byte_buffer_from_string_view(const string_view_t* str);

/**
 * @brief 销毁字节缓冲区。
 *
 * @param buffer 字节缓冲区指针。
 */
NSERVER_API void byte_buffer_destroy(byte_buffer_t* buffer);

/**
 * @brief 获取字节缓冲区容量。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 容量。
 */
NSERVER_API uint64_t byte_buffer_capacity(const byte_buffer_t* buffer);

/**
 * @brief 获取可读字节数。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 可读字节数。
 */
NSERVER_API uint64_t byte_buffer_readable_bytes(const byte_buffer_t* buffer);

/**
 * @brief 获取可写字节数。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 可写字节数。
 */
NSERVER_API uint64_t byte_buffer_writable_bytes(const byte_buffer_t* buffer);

/**
 * @brief 判断是否有数据可读。
 *
 * @param buffer 字节缓冲区指针。
 * @param length 需要读取的字节数。
 * @return bool 是否可读。
 */
NSERVER_API bool byte_buffer_is_readable(const byte_buffer_t* buffer, uint64_t length);

/**
 * @brief 判断是否有空间可写。
 *
 * @param buffer 字节缓冲区指针。
 * @param length 需要写入的字节数。
 * @return bool 是否可写。
 */
NSERVER_API bool byte_buffer_is_writable(const byte_buffer_t* buffer, uint64_t length);

/**
 * @brief 清空字节缓冲区（保留容量）。
 *
 * @param buffer 字节缓冲区指针。
 */
NSERVER_API void byte_buffer_clear(byte_buffer_t* buffer);

/**
 * @brief 重置读写指针。
 *
 * @param buffer 字节缓冲区指针。
 */
NSERVER_API void byte_buffer_reset(byte_buffer_t* buffer);

/**
 * @brief 压缩字节缓冲区（移动可读数据到开头）。
 *
 * @param buffer 字节缓冲区指针。
 */
NSERVER_API void byte_buffer_compact(byte_buffer_t* buffer);

/**
 * @brief 读取字节。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint8_t 字节值。
 */
NSERVER_API uint8_t byte_buffer_read_byte(byte_buffer_t* buffer);

/**
 * @brief 读取字节数组。
 *
 * @param buffer 字节缓冲区指针。
 * @param out 输出缓冲区。
 * @param length 长度。
 * @return uint64_t 实际读取的字节数。
 */
NSERVER_API uint64_t byte_buffer_read_bytes(byte_buffer_t* buffer, uint8_t* out, uint64_t length);

/**
 * @brief 读取int16（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return int16_t 整数值。
 */
NSERVER_API int16_t byte_buffer_read_int16(byte_buffer_t* buffer);

/**
 * @brief 读取uint16（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint16_t 无符号整数值。
 */
NSERVER_API uint16_t byte_buffer_read_uint16(byte_buffer_t* buffer);

/**
 * @brief 读取int32（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return int32_t 整数值。
 */
NSERVER_API int32_t byte_buffer_read_int32(byte_buffer_t* buffer);

/**
 * @brief 读取uint32（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint32_t 无符号整数值。
 */
NSERVER_API uint32_t byte_buffer_read_uint32(byte_buffer_t* buffer);

/**
 * @brief 读取int64（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return int64_t 整数值。
 */
NSERVER_API int64_t byte_buffer_read_int64(byte_buffer_t* buffer);

/**
 * @brief 读取uint64（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 无符号整数值。
 */
NSERVER_API uint64_t byte_buffer_read_uint64(byte_buffer_t* buffer);

/**
 * @brief 读取float（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return float 浮点数值。
 */
NSERVER_API float byte_buffer_read_float(byte_buffer_t* buffer);

/**
 * @brief 读取double（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @return double 双精度浮点数值。
 */
NSERVER_API double byte_buffer_read_double(byte_buffer_t* buffer);

/**
 * @brief 读取字符串视图（先读长度，再读数据）。
 *
 * @param buffer 字节缓冲区指针。
 * @return string_view_t 字符串视图。
 */
NSERVER_API string_view_t byte_buffer_read_string_view(byte_buffer_t* buffer);

/**
 * @brief 跳过指定字节数。
 *
 * @param buffer 字节缓冲区指针。
 * @param length 跳过的字节数。
 */
NSERVER_API void byte_buffer_skip_bytes(byte_buffer_t* buffer, uint64_t length);

/**
 * @brief 回退指定字节数。
 *
 * @param buffer 字节缓冲区指针。
 * @param length 回退的字节数。
 */
NSERVER_API void byte_buffer_rewind_bytes(byte_buffer_t* buffer, uint64_t length);

/**
 * @brief 写入字节。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 字节值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_byte(byte_buffer_t* buffer, uint8_t value);

/**
 * @brief 写入字节数组。
 *
 * @param buffer 字节缓冲区指针。
 * @param bytes 字节数组指针。
 * @param length 长度。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_bytes(byte_buffer_t* buffer, const uint8_t* bytes, uint64_t length);

/**
 * @brief 写入int16（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_int16(byte_buffer_t* buffer, int16_t value);

/**
 * @brief 写入uint16（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 无符号整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_uint16(byte_buffer_t* buffer, uint16_t value);

/**
 * @brief 写入int32（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_int32(byte_buffer_t* buffer, int32_t value);

/**
 * @brief 写入uint32（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 无符号整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_uint32(byte_buffer_t* buffer, uint32_t value);

/**
 * @brief 写入int64（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_int64(byte_buffer_t* buffer, int64_t value);

/**
 * @brief 写入uint64（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 无符号整数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_uint64(byte_buffer_t* buffer, uint64_t value);

/**
 * @brief 写入float（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 浮点数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_float(byte_buffer_t* buffer, float value);

/**
 * @brief 写入double（小端序）。
 *
 * @param buffer 字节缓冲区指针。
 * @param value 双精度浮点数值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_double(byte_buffer_t* buffer, double value);

/**
 * @brief 写入C字符串。
 *
 * @param buffer 字节缓冲区指针。
 * @param cstr C字符串指针。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_cstr(byte_buffer_t* buffer, const char* cstr);

/**
 * @brief 写入字符串视图。
 *
 * @param buffer 字节缓冲区指针。
 * @param view 字符串视图指针。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int byte_buffer_write_string_view(byte_buffer_t* buffer, const string_view_t* view);

/**
 * @brief 标记读位置。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 标记的读位置。
 */
NSERVER_API uint64_t byte_buffer_mark_reader_index(byte_buffer_t* buffer);

/**
 * @brief 标记写位置。
 *
 * @param buffer 字节缓冲区指针。
 * @return uint64_t 标记的写位置。
 */
NSERVER_API uint64_t byte_buffer_mark_writer_index(byte_buffer_t* buffer);

/**
 * @brief 重置到标记的读位置。
 *
 * @param buffer 字节缓冲区指针。
 * @param mark 标记的读位置。
 */
NSERVER_API void byte_buffer_reset_reader_index(byte_buffer_t* buffer, uint64_t mark);

/**
 * @brief 重置到标记的写位置。
 *
 * @param buffer 字节缓冲区指针。
 * @param mark 标记的写位置。
 */
NSERVER_API void byte_buffer_reset_writer_index(byte_buffer_t* buffer, uint64_t mark);

/**
 * @brief 获取可读数据的指针（零拷贝）。
 *
 * @param buffer 字节缓冲区指针。
 * @param out_length 输出长度指针。
 * @return const uint8_t* 数据指针。
 */
NSERVER_API const uint8_t* byte_buffer_get_readable_pointer(const byte_buffer_t* buffer, uint64_t* out_length);

/**
 * @brief 获取可写空间的指针（零拷贝）。
 *
 * @param buffer 字节缓冲区指针。
 * @param out_length 输出长度指针。
 * @return uint8_t* 数据指针。
 */
NSERVER_API uint8_t* byte_buffer_get_writable_pointer(byte_buffer_t* buffer, uint64_t* out_length);

/**
 * @brief 通知已写入指定字节数。
 *
 * @param buffer 字节缓冲区指针。
 * @param length 已写入的字节数。
 */
NSERVER_API void byte_buffer_writer_index_advanced(byte_buffer_t* buffer, uint64_t length);

#ifdef __cplusplus
}
#endif

#endif
