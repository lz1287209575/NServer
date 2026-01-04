#ifndef PLATFORM_H
#define PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "error_codes.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
typedef HANDLE nserver_thread_t;
typedef CRITICAL_SECTION nserver_mutex_t;
typedef CONDITION_VARIABLE nserver_condition_t;
typedef SOCKET nserver_socket_t;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/time.h>
typedef pthread_t nserver_thread_t;
typedef pthread_mutex_t nserver_mutex_t;
typedef pthread_cond_t nserver_condition_t;
typedef int nserver_socket_t;
#endif

/**
 * @brief 线程数据结构体。
 *
 * 用于线程创建时的内部数据传递。
 */
typedef struct {
  nserver_thread_t handle;      // 线程句柄
  void *(*func)(void *);       // 线程函数
  void *arg;                    // 线程参数
} nserver_thread_data_t;

/**
 * @brief 时间规格结构体。
 *
 * 用于表示精确的时间，支持秒和纳秒级精度。
 */
typedef struct {
  uint64_t seconds;             // 秒
  uint64_t nanoseconds;         // 纳秒
} nserver_timespec_t;

/**
 * @brief 初始化互斥锁。
 *
 * @param mutex 互斥锁指针。
 * @return NServerError 错误代码。
 */
NServerError platform_mutex_init(nserver_mutex_t *mutex);

/**
 * @brief 销毁互斥锁。
 *
 * @param mutex 互斥锁指针。
 */
void platform_mutex_destroy(nserver_mutex_t *mutex);

/**
 * @brief 加锁互斥锁。
 *
 * 如果互斥锁已被占用，则阻塞等待。
 *
 * @param mutex 互斥锁指针。
 */
void platform_mutex_lock(nserver_mutex_t *mutex);

/**
 * @brief 解锁互斥锁。
 *
 * @param mutex 互斥锁指针。
 */
void platform_mutex_unlock(nserver_mutex_t *mutex);

/**
 * @brief 尝试加锁互斥锁（非阻塞）。
 *
 * @param mutex 互斥锁指针。
 * @return bool 如果成功加锁返回 true，否则返回 false。
 */
bool platform_mutex_trylock(nserver_mutex_t *mutex);

/**
 * @brief 初始化条件变量。
 *
 * @param cond 条件变量指针。
 * @return NServerError 错误代码。
 */
NServerError platform_condition_init(nserver_condition_t *cond);

/**
 * @brief 销毁条件变量。
 *
 * @param cond 条件变量指针。
 */
void platform_condition_destroy(nserver_condition_t *cond);

/**
 * @brief 等待条件变量。
 *
 * 释放互斥锁并等待信号，收到信号后重新获取互斥锁。
 *
 * @param cond 条件变量指针。
 * @param mutex 关联的互斥锁指针。
 */
void platform_condition_wait(nserver_condition_t *cond, nserver_mutex_t *mutex);

/**
 * @brief 等待条件变量（带超时）。
 *
 * 释放互斥锁并等待信号，收到信号或超时后重新获取互斥锁。
 *
 * @param cond 条件变量指针。
 * @param mutex 关联的互斥锁指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return bool 如果收到信号返回 true，超时返回 false。
 */
bool platform_condition_timedwait(nserver_condition_t *cond,
                                  nserver_mutex_t *mutex, uint64_t timeout_ms);

/**
 * @brief 唤醒一个等待的线程。
 *
 * @param cond 条件变量指针。
 */
void platform_condition_signal(nserver_condition_t *cond);

/**
 * @brief 唤醒所有等待的线程。
 *
 * @param cond 条件变量指针。
 */
void platform_condition_broadcast(nserver_condition_t *cond);

/**
 * @brief 创建线程。
 *
 * @param thread 线程句柄指针。
 * @param func 线程函数。
 * @param arg 线程参数。
 * @return NServerError 错误代码。
 */
NServerError platform_thread_create(nserver_thread_t *thread,
                                    void *(*func)(void *), void *arg);

/**
 * @brief 等待线程结束并获取返回值。
 *
 * @param thread 线程句柄。
 * @param retval 接收返回值的指针。
 */
void platform_thread_join(nserver_thread_t thread, void **retval);

/**
 * @brief 分离线程。
 *
 * 分离后的线程在结束时自动释放资源。
 *
 * @param thread 线程句柄。
 */
void platform_thread_detach(nserver_thread_t thread);

/**
 * @brief 退出当前线程。
 *
 * @param retval 线程返回值。
 */
void platform_thread_exit(void *retval);

/**
 * @brief 创建套接字。
 *
 * @param sock 套接字指针。
 * @param domain 地址族（如 AF_INET、AF_INET6）。
 * @param type 套接字类型（如 SOCK_STREAM、SOCK_DGRAM）。
 * @param protocol 协议（通常为 0）。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_create(nserver_socket_t *sock, int domain,
                                    int type, int protocol);

/**
 * @brief 关闭套接字。
 *
 * @param sock 套接字。
 */
void platform_socket_close(nserver_socket_t sock);

/**
 * @brief 绑定套接字到地址和端口。
 *
 * @param sock 套接字。
 * @param host 主机地址。
 * @param port 端口号。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_bind(nserver_socket_t sock, const char *host,
                                  int port);

/**
 * @brief 监听套接字连接。
 *
 * @param sock 套接字。
 * @param backlog 等待连接队列的最大长度。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_listen(nserver_socket_t sock, int backlog);

/**
 * @brief 接受连接。
 *
 * @param sock 监听套接字。
 * @param client_sock 接收客户端套接字的指针。
 * @param client_ip 接收客户端 IP 地址的缓冲区。
 * @param ip_len IP 地址缓冲区大小。
 * @param client_port 接收客户端端口号的指针。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_accept(nserver_socket_t sock,
                                    nserver_socket_t *client_sock,
                                    char *client_ip, size_t ip_len,
                                    int *client_port);

/**
 * @brief 连接到服务器。
 *
 * @param sock 套接字。
 * @param host 服务器地址。
 * @param port 服务器端口号。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_connect(nserver_socket_t sock, const char *host,
                                     int port);

/**
 * @brief 发送数据。
 *
 * @param sock 套接字。
 * @param data 数据指针。
 * @param len 数据长度。
 * @param sent 实际发送的数据量。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_send(nserver_socket_t sock, const void *data,
                                  size_t len, size_t *sent);

/**
 * @brief 接收数据。
 *
 * @param sock 套接字。
 * @param data 接收缓冲区。
 * @param len 缓冲区大小。
 * @param received 实际接收的数据量。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_recv(nserver_socket_t sock, void *data, size_t len,
                                  size_t *received);

/**
 * @brief 设置套接字为非阻塞模式。
 *
 * @param sock 套接字。
 * @param nonblocking 是否非阻塞。
 * @return NServerError 错误代码。
 */
NServerError platform_socket_set_nonblocking(nserver_socket_t sock,
                                             bool nonblocking);

/**
 * @brief 获取当前时间（毫秒）。
 *
 * @return uint64_t 从某个固定点开始的毫秒数。
 */
uint64_t platform_get_time_ms(void);

/**
 * @brief 获取当前时间（微秒）。
 *
 * @return uint64_t 从某个固定点开始的微秒数。
 */
uint64_t platform_get_time_us(void);

/**
 * @brief 休眠指定毫秒数。
 *
 * @param ms 休眠毫秒数。
 */
void platform_sleep_ms(uint64_t ms);

/**
 * @brief 休眠指定微秒数。
 *
 * @param us 休眠微秒数。
 */
void platform_sleep_us(uint64_t us);

#ifdef __cplusplus
}
#endif

#endif
