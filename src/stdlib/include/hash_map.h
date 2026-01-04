/**
 * @file hash_map.h
 * @brief 哈希表，用于键值对存储。
 */

#ifndef HASH_MAP_H
#define HASH_MAP_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 哈希函数指针类型。
 *
 * @param key 键指针。
 * @return uint64_t 哈希值。
 */
typedef uint64_t (*hash_func_t)(const void* key);

/**
 * @brief 哈希表比较函数指针类型。
 *
 * @param key1 第一个键。
 * @param key2 第二个键。
 * @return int 小于 0 表示 key1 < key2，等于 0 表示相等，大于 0 表示 key1 > key2。
 */
typedef int (*hash_cmp_func_t)(const void* key1, const void* key2);

/**
 * @brief 哈希表节点结构体。
 *
 * 链地址法解决冲突的节点。
 */
typedef struct hash_map_node {
    struct hash_map_node* next;  // 下一个节点（用于解决哈希冲突）
    void* key;                    // 键指针
    void* value;                  // 值指针
    uint64_t hash;                // 哈希值（缓存）
} hash_map_node_t;

/**
 * @brief 哈希表结构体。
 */
typedef struct hash_map {
    hash_map_node_t** buckets;    // 哈希桶数组
    size_t bucket_count;           // 桶的数量
    size_t size;                   // 当前键值对数量
    size_t key_size;               // 键的大小
    size_t value_size;             // 值的大小
    hash_func_t hash_func;         // 哈希函数
    hash_cmp_func_t cmp_func;      // 比较函数
    float load_factor;             // 负载因子（触发扩容的阈值）
} hash_map_t;

/**
 * @brief 创建哈希表。
 *
 * @param key_size 键的大小。
 * @param value_size 值的大小。
 * @param hash_func 哈希函数。
 * @param cmp_func 比较函数。
 * @return hash_map_t* 哈希表指针，失败返回 NULL。
 */
NSERVER_API hash_map_t* hash_map_create(size_t key_size, size_t value_size, hash_func_t hash_func, hash_cmp_func_t cmp_func);

/**
 * @brief 销毁哈希表。
 *
 * @param map 哈希表指针。
 */
NSERVER_API void hash_map_destroy(hash_map_t* map);

/**
 * @brief 向哈希表添加或更新键值对。
 *
 * @param map 哈希表指针。
 * @param key 键指针。
 * @param value 值指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError hash_map_put(hash_map_t* map, const void* key, const void* value);

/**
 * @brief 从哈希表获取值。
 *
 * @param map 哈希表指针。
 * @param key 键指针。
 * @param value 接收值的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError hash_map_get(const hash_map_t* map, const void* key, void* value);

/**
 * @brief 从哈希表移除键值对。
 *
 * @param map 哈希表指针。
 * @param key 键指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError hash_map_remove(hash_map_t* map, const void* key);

/**
 * @brief 检查哈希表是否包含指定键。
 *
 * @param map 哈希表指针。
 * @param key 键指针。
 * @return bool 如果包含返回 true，否则返回 false。
 */
NSERVER_API bool hash_map_contains(const hash_map_t* map, const void* key);

/**
 * @brief 获取哈希表中的键值对数量。
 *
 * @param map 哈希表指针。
 * @return size_t 键值对数量。
 */
NSERVER_API size_t hash_map_size(const hash_map_t* map);

/**
 * @brief 检查哈希表是否为空。
 *
 * @param map 哈希表指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool hash_map_empty(const hash_map_t* map);

/**
 * @brief 清空哈希表。
 *
 * @param map 哈希表指针。
 */
NSERVER_API void hash_map_clear(hash_map_t* map);

/**
 * @brief 预留哈希表容量。
 *
 * @param map 哈希表指针。
 * @param capacity 预期容量。
 */
NSERVER_API void hash_map_reserve(hash_map_t* map, size_t capacity);

/**
 * @brief 字节数组哈希函数。
 *
 * @param data 数据指针。
 * @return uint64_t 哈希值。
 */
NSERVER_API uint64_t hash_map_hash_bytes(const void* data, size_t len);

/**
 * @brief int32 类型哈希函数。
 *
 * @param key 键指针（指向 int32）。
 * @return uint64_t 哈希值。
 */
NSERVER_API uint64_t hash_map_hash_int32(const void* key);

/**
 * @brief int64 类型哈希函数。
 *
 * @param key 键指针（指向 int64）。
 * @return uint64_t 哈希值。
 */
NSERVER_API uint64_t hash_map_hash_int64(const void* key);

/**
 * @brief 字符串哈希函数。
 *
 * @param key 键指针（指向 C 字符串）。
 * @return uint64_t 哈希值。
 */
NSERVER_API uint64_t hash_map_hash_string(const void* key);

#ifdef __cplusplus
}
#endif

#endif
