#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include "common.h"
#include "error_codes.h"
#include "platform.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <semaphore.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 信号量结构体。
 *
 * 跨平台的信号量实现，用于线程间的同步和资源计数。
 */
typedef struct {
#ifdef _WIN32
  HANDLE handle; // Windows 信号量句柄
#else
  sem_t sem; // POSIX 信号量
#endif
} semaphore_t;

/**
 * @brief 创建信号量。
 *
 * @param initial_value 信号量初始值。
 * @return semaphore_t* 信号量指针，失败返回 NULL。
 */
NSERVER_API semaphore_t *semaphore_create(int initial_value);

/**
 * @brief 销毁信号量。
 *
 * @param sem 信号量指针。
 */
NSERVER_API void semaphore_destroy(semaphore_t *sem);

/**
 * @brief 等待信号量（P 操作）。
 *
 * 如果信号量值大于 0，则减 1 并返回；否则阻塞等待。
 *
 * @param sem 信号量指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError semaphore_wait(semaphore_t *sem);

/**
 * @brief 等待信号量（带超时）。
 *
 * 如果信号量值大于 0，则减 1 并返回；否则等待直到超时。
 *
 * @param sem 信号量指针。
 * @param timeout_ms 超时时间（毫秒）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError semaphore_timedwait(semaphore_t *sem,
                                             uint64_t timeout_ms);

/**
 * @brief 释放信号量（V 操作）。
 *
 * 增加信号量值，可能唤醒等待的线程。
 *
 * @param sem 信号量指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError semaphore_post(semaphore_t *sem);

/**
 * @brief 获取信号量当前值。
 *
 * @param sem 信号量指针。
 * @return int 信号量当前值。
 */
NSERVER_API int semaphore_get_value(const semaphore_t *sem);

#ifdef __cplusplus
}
#endif

#endif
