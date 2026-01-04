/**
 * @file channel.h
 * @brief 协程通道模块，提供协程间通信机制。
 */

#ifndef CHANNEL_H
#define CHANNEL_H

#include "common.h"
#include "error_codes.h"
#include "mutex.h"
#include "condition.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 通道结构体。
 */
typedef struct channel {
    void* buffer;
    size_t capacity;
    size_t size;
    size_t element_size;
    mutex_t mutex;
    condition_t send_cond;
    condition_t recv_cond;
    bool is_closed;
    char name[64];
    int64_t total_sends;
    int64_t total_receives;
} channel_t;

/**
 * @brief 通道统计信息。
 */
typedef struct channel_stats {
    size_t capacity;
    size_t size;
    bool is_closed;
    int64_t total_sends;
    int64_t total_receives;
    int64_t send_count;
    int64_t receive_count;
} channel_stats_t;

/**
 * @brief 创建通道。
 *
 * @param ch 通道结构体指针。
 * @param capacity 容量（0表示无缓冲通道）。
 * @param element_size 元素大小。
 * @param name 通道名称。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_create(channel_t* ch, size_t capacity, size_t element_size, const char* name);

/**
 * @brief 销毁通道。
 *
 * @param ch 通道结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_destroy(channel_t* ch);

/**
 * @brief 发送数据（阻塞）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_send(channel_t* ch, void* data);

/**
 * @brief 接收数据（阻塞）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_recv(channel_t* ch, void* data);

/**
 * @brief 发送数据（带超时）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_send_timeout(channel_t* ch, void* data, int64_t timeout_ms);

/**
 * @brief 接收数据（带超时）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_recv_timeout(channel_t* ch, void* data, int64_t timeout_ms);

/**
 * @brief 尝试发送数据（非阻塞）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_try_send(channel_t* ch, void* data);

/**
 * @brief 尝试接收数据（非阻塞）。
 *
 * @param ch 通道结构体指针。
 * @param data 数据指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_try_recv(channel_t* ch, void* data);

/**
 * @brief 关闭通道。
 *
 * @param ch 通道结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_close(channel_t* ch);

/**
 * @brief 判断通道是否已关闭。
 *
 * @param ch 通道结构体指针。
 * @return bool 是否已关闭。
 */
NSERVER_API bool channel_is_closed(const channel_t* ch);

/**
 * @brief 获取通道统计信息。
 *
 * @param ch 通道结构体指针。
 * @param stats 统计信息结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError channel_get_stats(const channel_t* ch, channel_stats_t* stats);

#ifdef __cplusplus
}
#endif

#endif
