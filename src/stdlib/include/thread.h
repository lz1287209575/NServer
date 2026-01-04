#ifndef THREAD_H
#define THREAD_H

#include "common.h"
#include "platform.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 线程结构体。
 *
 * 封装平台相关的线程句柄，提供跨平台的线程操作接口。
 */
typedef struct {
    nserver_thread_t handle;  // 平台相关的线程句柄
} thread_t;

/**
 * @brief 线程函数指针类型。
 *
 * @param arg 传递给线程函数的参数。
 * @return void* 线程返回值。
 */
typedef void* (*thread_func_t)(void* arg);

/**
 * @brief 创建并启动新线程。
 *
 * @param func 线程函数指针。
 * @param arg 传递给线程函数的参数。
 * @return thread_t* 线程对象指针，失败返回 NULL。
 */
NSERVER_API thread_t* thread_create(thread_func_t func, void* arg);

/**
 * @brief 销毁线程对象。
 *
 * @param thread 线程对象指针。
 */
NSERVER_API void thread_destroy(thread_t* thread);

/**
 * @brief 等待线程结束并获取返回值。
 *
 * @param thread 线程对象指针。
 * @param retval 接收线程返回值的指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError thread_join(thread_t* thread, void** retval);

/**
 * @brief 分离线程，使其在结束时自动释放资源。
 *
 * @param thread 线程对象指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError thread_detach(thread_t* thread);

/**
 * @brief 退出当前线程。
 *
 * @param retval 线程返回值。
 */
NSERVER_API void thread_exit(void* retval);

/**
 * @brief 获取当前线程的线程对象。
 *
 * @return thread_t* 当前线程对象指针。
 */
NSERVER_API thread_t* thread_self(void);

/**
 * @brief 比较两个线程是否相同。
 *
 * @param a 第一个线程对象指针。
 * @param b 第二个线程对象指针。
 * @return bool 如果是同一线程返回 true，否则返回 false。
 */
NSERVER_API bool thread_equals(const thread_t* a, const thread_t* b);

#ifdef __cplusplus
}
#endif

#endif
