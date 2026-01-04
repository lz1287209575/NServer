/**
 * @file condition.h
 * @brief 条件变量，用于线程间的等待和通知。
 */

#ifndef CONDITION_H
#define CONDITION_H

#include "common.h"
#include "mutex.h"
#include "platform.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 条件变量结构体。
 *
 * 用于线程间的等待和通知机制，通常与互斥锁配合使用。
 */
typedef struct {
    nserver_condition_t cond;  // 平台相关的条件变量句柄
} condition_t;

/**
 * @brief 创建条件变量。
 *
 * @return condition_t* 条件变量指针，失败返回 NULL。
 */
NSERVER_API condition_t* condition_create(void);

/**
 * @brief 销毁条件变量。
 *
 * @param cond 条件变量指针。
 */
NSERVER_API void condition_destroy(condition_t* cond);

/**
 * @brief 等待条件变量。
 *
 * 释放互斥锁并等待信号，收到信号后重新获取互斥锁。
 *
 * @param cond 条件变量指针。
 * @param mutex 关联的互斥锁指针。
 */
NSERVER_API void condition_wait(condition_t* cond, mutex_t* mutex);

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
NSERVER_API bool condition_timedwait(condition_t* cond, mutex_t* mutex, uint64_t timeout_ms);

/**
 * @brief 唤醒一个等待的线程。
 *
 * @param cond 条件变量指针。
 */
NSERVER_API void condition_signal(condition_t* cond);

/**
 * @brief 唤醒所有等待的线程。
 *
 * @param cond 条件变量指针。
 */
NSERVER_API void condition_broadcast(condition_t* cond);

/**
 * @brief 初始化嵌入在结构体中的条件变量。
 *
 * 用于当条件变量是结构体的成员而不是动态分配时的初始化。
 *
 * @param cond 条件变量指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError condition_init(condition_t* cond);

/**
 * @brief 销毁嵌入在结构体中的条件变量。
 *
 * 用于当条件变量是结构体的成员而不是动态分配时的销毁。
 *
 * @param cond 条件变量指针。
 */
NSERVER_API void condition_deinit(condition_t* cond);

#ifdef __cplusplus
}
#endif

#endif
