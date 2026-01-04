/**
 * @file linked_list.h
 * @brief 双向链表。
 */

#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 双向链表节点结构体。
 */
typedef struct linked_list_node {
    struct linked_list_node* prev;  // 前驱节点
    struct linked_list_node* next;  // 后继节点
    void* data;                     // 数据指针
} linked_list_node_t;

/**
 * @brief 双向链表结构体。
 */
typedef struct {
    linked_list_node_t* head;   // 头节点
    linked_list_node_t* tail;   // 尾节点
    size_t size;                // 节点数量
    size_t element_size;        // 元素大小
} linked_list_t;

/**
 * @brief 创建双向链表。
 *
 * @param element_size 元素大小。
 * @return linked_list_t* 链表指针，失败返回 NULL。
 */
NSERVER_API linked_list_t* linked_list_create(size_t element_size);

/**
 * @brief 销毁双向链表。
 *
 * @param list 链表指针。
 */
NSERVER_API void linked_list_destroy(linked_list_t* list);

/**
 * @brief 清空双向链表。
 *
 * @param list 链表指针。
 */
NSERVER_API void linked_list_clear(linked_list_t* list);

/**
 * @brief 在链表末尾添加元素。
 *
 * @param list 链表指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_push_back(linked_list_t* list, void* data);

/**
 * @brief 在链表头部添加元素。
 *
 * @param list 链表指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_push_front(linked_list_t* list, void* data);

/**
 * @brief 从链表末尾移除元素。
 *
 * @param list 链表指针。
 * @param data 接收数据的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_pop_back(linked_list_t* list, void* data);

/**
 * @brief 从链表头部移除元素。
 *
 * @param list 链表指针。
 * @param data 接收数据的缓冲区。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_pop_front(linked_list_t* list, void* data);

/**
 * @brief 在指定节点前插入元素。
 *
 * @param list 链表指针。
 * @param node 指定节点。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_insert(linked_list_t* list, linked_list_node_t* node, void* data);

/**
 * @brief 删除指定节点。
 *
 * @param list 链表指针。
 * @param node 要删除的节点。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_erase(linked_list_t* list, linked_list_node_t* node);

/**
 * @brief 删除指定数据的节点。
 *
 * @param list 链表指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError linked_list_remove(linked_list_t* list, void* data);

/**
 * @brief 获取链表头节点。
 *
 * @param list 链表指针。
 * @return linked_list_node_t* 头节点指针，空链表返回 NULL。
 */
NSERVER_API linked_list_node_t* linked_list_front(const linked_list_t* list);

/**
 * @brief 获取链表尾节点。
 *
 * @param list 链表指针。
 * @return linked_list_node_t* 尾节点指针，空链表返回 NULL。
 */
NSERVER_API linked_list_node_t* linked_list_back(const linked_list_t* list);

/**
 * @brief 获取节点的下一个节点。
 *
 * @param node 节点指针。
 * @return linked_list_node_t* 下一个节点指针，已是末尾节点返回 NULL。
 */
NSERVER_API linked_list_node_t* linked_list_next(const linked_list_node_t* node);

/**
 * @brief 获取节点的上一个节点。
 *
 * @param node 节点指针。
 * @return linked_list_node_t* 上一个节点指针，已是首节点返回 NULL。
 */
NSERVER_API linked_list_node_t* linked_list_prev(const linked_list_node_t* node);

/**
 * @brief 获取节点的数据。
 *
 * @param node 节点指针。
 * @return void* 数据指针。
 */
NSERVER_API void* linked_list_node_data(const linked_list_node_t* node);

/**
 * @brief 获取链表大小。
 *
 * @param list 链表指针。
 * @return size_t 节点数量。
 */
NSERVER_API size_t linked_list_size(const linked_list_t* list);

/**
 * @brief 检查链表是否为空。
 *
 * @param list 链表指针。
 * @return bool 如果为空返回 true，否则返回 false。
 */
NSERVER_API bool linked_list_empty(const linked_list_t* list);

/**
 * @brief 查找指定数据的节点。
 *
 * @param list 链表指针。
 * @param data 数据指针。
 * @param cmp 比较函数，返回 0 表示相等。
 * @return linked_list_node_t* 找到的节点指针，未找到返回 NULL。
 */
NSERVER_API linked_list_node_t* linked_list_find(const linked_list_t* list, void* data, int (*cmp)(const void*, const void*));

#ifdef __cplusplus
}
#endif

#endif
