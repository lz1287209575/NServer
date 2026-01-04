/**
 * @file bitset.h
 * @brief 位集合，用于高效的位操作。
 */

#ifndef BITSET_H
#define BITSET_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 位集合结构体。
 *
 * 使用位数组存储布尔值，支持高效的位操作。
 */
typedef struct {
    uint64_t* data;      // 位数组数据
    size_t size;         // 当前位数（总比特数）
    size_t capacity;     // 容量（总比特数）
} bitset_t;

/**
 * @brief 创建位集合。
 *
 * @param initial_size 初始大小（位数）。
 * @return bitset_t* 位集合指针，失败返回 NULL。
 */
NSERVER_API bitset_t* bitset_create(size_t initial_size);

/**
 * @brief 销毁位集合。
 *
 * @param bitset 位集合指针。
 */
NSERVER_API void bitset_destroy(bitset_t* bitset);

/**
 * @brief 设置指定位为 1。
 *
 * @param bitset 位集合指针。
 * @param index 位索引。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_set(bitset_t* bitset, size_t index);

/**
 * @brief 清除指定位（设为 0）。
 *
 * @param bitset 位集合指针。
 * @param index 位索引。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_clear(bitset_t* bitset, size_t index);

/**
 * @brief 测试指定位的值。
 *
 * @param bitset 位集合指针。
 * @param index 位索引。
 * @return bool 如果位为 1 返回 true，否则返回 false。
 */
NSERVER_API bool bitset_test(const bitset_t* bitset, size_t index);

/**
 * @brief 切换指定位的值（0 变 1，1 变 0）。
 *
 * @param bitset 位集合指针。
 * @param index 位索引。
 * @return bool 切换后的值。
 */
NSERVER_API bool bitset_toggle(bitset_t* bitset, size_t index);

/**
 * @brief 设置所有位为 1。
 *
 * @param bitset 位集合指针。
 */
NSERVER_API void bitset_set_all(bitset_t* bitset);

/**
 * @brief 清除所有位（设为 0）。
 *
 * @param bitset 位集合指针。
 */
NSERVER_API void bitset_clear_all(bitset_t* bitset);

/**
 * @brief 反转所有位的值（0 变 1，1 变 0）。
 *
 * @param bitset 位集合指针。
 */
NSERVER_API void bitset_flip_all(bitset_t* bitset);

/**
 * @brief 获取位集合的大小（位数）。
 *
 * @param bitset 位集合指针。
 * @return size_t 位数。
 */
NSERVER_API size_t bitset_size(const bitset_t* bitset);

/**
 * @brief 获取值为 1 的位数。
 *
 * @param bitset 位集合指针。
 * @return size_t 值为 1 的位数。
 */
NSERVER_API size_t bitset_count(const bitset_t* bitset);

/**
 * @brief 检查所有位是否都为 0。
 *
 * @param bitset 位集合指针。
 * @return bool 如果都为 0 返回 true，否则返回 false。
 */
NSERVER_API bool bitset_empty(const bitset_t* bitset);

/**
 * @brief 检查是否至少有一位为 1。
 *
 * @param bitset 位集合指针。
 * @return bool 如果至少有一位为 1 返回 true，否则返回 false。
 */
NSERVER_API bool bitset_any(const bitset_t* bitset);

/**
 * @brief 检查是否所有位都为 0。
 *
 * @param bitset 位集合指针。
 * @return bool 如果所有位都为 0 返回 true，否则返回 false。
 */
NSERVER_API bool bitset_none(const bitset_t* bitset);

/**
 * @brief 复制位集合。
 *
 * @param bitset 位集合指针。
 * @return bitset_t* 新的位集合指针，失败返回 NULL。
 */
NSERVER_API bitset_t* bitset_copy(const bitset_t* bitset);

/**
 * @brief 按位与操作（dest = dest & src）。
 *
 * @param dest 目标位集合指针。
 * @param src 源位集合指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_and(bitset_t* dest, const bitset_t* src);

/**
 * @brief 按位或操作（dest = dest | src）。
 *
 * @param dest 目标位集合指针。
 * @param src 源位集合指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_or(bitset_t* dest, const bitset_t* src);

/**
 * @brief 按位异或操作（dest = dest ^ src）。
 *
 * @param dest 目标位集合指针。
 * @param src 源位集合指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_xor(bitset_t* dest, const bitset_t* src);

/**
 * @brief 按位取反操作（bitset = ~bitset）。
 *
 * @param bitset 位集合指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError bitset_not(bitset_t* bitset);

/**
 * @brief 查找第一个值为 1 的位。
 *
 * @param bitset 位集合指针。
 * @return int 位索引，未找到返回 -1。
 */
NSERVER_API int bitset_find_first(const bitset_t* bitset);

/**
 * @brief 从指定位置开始查找下一个值为 1 的位。
 *
 * @param bitset 位集合指针。
 * @param start 起始位置。
 * @return int 位索引，未找到返回 -1。
 */
NSERVER_API int bitset_find_next(const bitset_t* bitset, size_t start);

#ifdef __cplusplus
}
#endif

#endif
