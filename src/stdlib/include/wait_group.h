/**
 * @file wait_group.h
 * @brief 等待组模块，提供等待组实现。
 */

#ifndef WAIT_GROUP_H
#define WAIT_GROUP_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 等待组结构体。
 */
typedef struct wait_group {
    atomic_int_t counter;
    mutex_t mutex;
    condition_t cond;
} wait_group_t;

/**
 * @brief 创建等待组。
 *
 * @return wait_group_t* 等待组指针，失败返回NULL。
 */
NSERVER_API wait_group_t* wait_group_create(void);

/**
 * @brief 销毁等待组。
 *
 * @param wg 等待组指针。
 */
NSERVER_API void wait_group_destroy(wait_group_t* wg);

/**
 * @brief 添加计数。
 *
 * @param wg 等待组指针。
 * @param delta 增量。
 */
NSERVER_API void wait_group_add(wait_group_t* wg, int delta);

/**
 * @brief 完成一个任务。
 *
 * @param wg 等待组指针。
 */
NSERVER_API void wait_group_done(wait_group_t* wg);

/**
 * @brief 等待（计数为0）。
 *
 * @param wg 等待组指针。
 */
NSERVER_API void wait_group_wait(wait_group_t* wg);

#ifdef __cplusplus
}
#endif

#endif
