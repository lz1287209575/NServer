/**
 * @file mutex.h
 * @brief 互斥锁，用于线程同步。
 */

#ifndef MUTEX_H
#define MUTEX_H

#include "common.h"
#include "platform.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 互斥锁结构体。
 *
 * 封装平台相关的互斥锁实现，提供跨平台的互斥锁操作。
 */
typedef struct {
    nserver_mutex_t mutex;  // 平台相关的互斥锁句柄
} mutex_t;

/**
 * @brief 创建互斥锁。
 *
 * @return mutex_t* 互斥锁指针，失败返回 NULL。
 */
NSERVER_API mutex_t* mutex_create(void);

/**
 * @brief 销毁互斥锁。
 *
 * @param mutex 互斥锁指针。
 */
NSERVER_API void mutex_destroy(mutex_t* mutex);

/**
 * @brief 加锁互斥锁。
 *
 * 如果互斥锁已被占用，则阻塞等待。
 *
 * @param mutex 互斥锁指针。
 */
NSERVER_API void mutex_lock(mutex_t* mutex);

/**
 * @brief 尝试加锁互斥锁（非阻塞）。
 *
 * @param mutex 互斥锁指针。
 * @return bool 如果成功加锁返回 true，否则返回 false。
 */
NSERVER_API bool mutex_trylock(mutex_t* mutex);

/**
 * @brief 解锁互斥锁。
 *
 * @param mutex 互斥锁指针。
 */
NSERVER_API void mutex_unlock(mutex_t* mutex);

/**
 * @brief 初始化嵌入在结构体中的互斥锁。
 *
 * 用于当互斥锁是结构体的成员而不是动态分配时的初始化。
 *
 * @param mutex 互斥锁指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError mutex_init(mutex_t* mutex);

/**
 * @brief 销毁嵌入在结构体中的互斥锁。
 *
 * 用于当互斥锁是结构体的成员而不是动态分配时的销毁。
 *
 * @param mutex 互斥锁指针。
 */
NSERVER_API void mutex_deinit(mutex_t* mutex);

/**
 * @brief 锁守卫结构体（RAII 模式）。
 *
 * 在作用域结束时自动释放锁，防止忘记解锁导致的死锁。
 */
typedef struct {
    mutex_t* mutex;  // 关联的互斥锁
} lock_guard_t;

/**
 * @brief 创建锁守卫。
 *
 * 创建时会自动加锁，销毁时自动解锁。
 *
 * @param mutex 互斥锁指针。
 * @return lock_guard_t 锁守卫对象。
 */
NSERVER_API lock_guard_t lock_guard_create(mutex_t* mutex);

/**
 * @brief 销毁锁守卫。
 *
 * 会自动解锁关联的互斥锁。
 *
 * @param guard 锁守卫指针。
 */
NSERVER_API void lock_guard_destroy(lock_guard_t* guard);

#ifdef __cplusplus
}
#endif

#endif
