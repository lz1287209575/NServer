/**
 * @file event_loop.h
 * @brief 事件循环，用于 I/O 多路复用。
 */

#ifndef EVENT_LOOP_H
#define EVENT_LOOP_H

#include "common.h"
#include "platform.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 事件标志枚举。
 *
 * 用于描述 socket 上关心的 I/O 事件类型。
 */
typedef enum {
    EVENT_READ = 1 << 0,    // 可读事件（socket 可读）
    EVENT_WRITE = 1 << 1,   // 可写事件（socket 可写）
    EVENT_ERROR = 1 << 2    // 错误事件（socket 发生错误）
} event_flags_t;

/**
 * @brief 事件回调函数指针类型。
 *
 * @param sock 触发事件的 socket。
 * @param events 事件标志（EVENT_READ、EVENT_WRITE、EVENT_ERROR 的组合）。
 * @param user_data 用户自定义数据。
 */
typedef void (*event_callback_t)(nserver_socket_t sock, int events, void* user_data);

/**
 * @brief 事件循环结构体（不透明）。
 *
 * 封装了事件循环的内部实现，提供跨平台的 I/O 多路复用接口。
 */
typedef struct event_loop event_loop_t;

/**
 * @brief 创建事件循环。
 *
 * @param max_events 最大同时监听的事件数量。
 * @return event_loop_t* 事件循环指针，失败返回 NULL。
 */
NSERVER_API event_loop_t* event_loop_create(size_t max_events);

/**
 * @brief 销毁事件循环。
 *
 * @param loop 事件循环指针。
 */
NSERVER_API void event_loop_destroy(event_loop_t* loop);

/**
 * @brief 向事件循环添加 socket。
 *
 * @param loop 事件循环指针。
 * @param sock 要监听的 socket。
 * @param events 事件标志（EVENT_READ、EVENT_WRITE、EVENT_ERROR 的组合）。
 * @param callback 事件回调函数。
 * @param user_data 用户自定义数据。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError event_loop_add(event_loop_t* loop, nserver_socket_t sock, int events, event_callback_t callback, void* user_data);

/**
 * @brief 修改 socket 的监听事件。
 *
 * @param loop 事件循环指针。
 * @param sock 要修改的 socket。
 * @param events 新的事件标志（EVENT_READ、EVENT_WRITE、EVENT_ERROR 的组合）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError event_loop_modify(event_loop_t* loop, nserver_socket_t sock, int events);

/**
 * @brief 从事件循环移除 socket。
 *
 * @param loop 事件循环指针。
 * @param sock 要移除的 socket。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError event_loop_remove(event_loop_t* loop, nserver_socket_t sock);

/**
 * @brief 运行事件循环。
 *
 * 阻塞等待事件发生，处理完所有就绪事件后返回。
 *
 * @param loop 事件循环指针。
 * @param timeout_ms 超时时间（毫秒），-1 表示无限等待。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError event_loop_run(event_loop_t* loop, int timeout_ms);

/**
 * @brief 停止事件循环。
 *
 * 设置停止标志，使正在运行的 event_loop_run 调用返回。
 *
 * @param loop 事件循环指针。
 */
NSERVER_API void event_loop_stop(event_loop_t* loop);

/**
 * @brief 检查事件循环是否正在运行。
 *
 * @param loop 事件循环指针。
 * @return bool 如果正在运行返回 true，否则返回 false。
 */
NSERVER_API bool event_loop_is_running(const event_loop_t* loop);

#ifdef __cplusplus
}
#endif

#endif
