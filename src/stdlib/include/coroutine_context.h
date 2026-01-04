/**
 * @file coroutine_context.h
 * @brief 协程上下文模块，提供协程上下文管理。
 */

#ifndef COROUTINE_CONTEXT_H
#define COROUTINE_CONTEXT_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 协程状态枚举。
 */
typedef enum coroutine_context_state {
    COROUTINE_CONTEXT_STATE_CREATED,
    COROUTINE_CONTEXT_STATE_RUNNING,
    COROUTINE_CONTEXT_STATE_SUSPENDED,
    COROUTINE_CONTEXT_STATE_FINISHED
} coroutine_context_state_t;

/**
 * @brief 协程函数类型。
 *
 * @param arg 参数。
 */
typedef void (*coroutine_func_t)(void* arg);

/**
 * @brief 协程上下文结构体。
 */
typedef struct coroutine_context {
    void* stack_ptr;
    void* stack_base;
    size_t stack_size;
    coroutine_func_t func;
    void* arg;
    coroutine_context_state_t state;
    uint64_t id;
    char name[64];
    int64_t switch_count;
} coroutine_context_t;

/**
 * @brief 协程上下文统计信息。
 */
typedef struct coroutine_context_stats {
    coroutine_context_state_t state;
    int64_t switch_count;
    int64_t total_runtime_ns;
    int64_t total_suspend_time_ns;
    size_t stack_size;
    size_t stack_used;
} coroutine_context_stats_t;

/**
 * @brief 创建协程上下文。
 *
 * @param ctx 上下文结构体指针。
 * @param func 协程函数。
 * @param arg 参数。
 * @param stack_size 栈大小。
 * @param name 名称。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_create(coroutine_context_t* ctx, coroutine_func_t func, 
                                                   void* arg, size_t stack_size, const char* name);

/**
 * @brief 销毁协程上下文。
 *
 * @param ctx 上下文结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_destroy(coroutine_context_t* ctx);

/**
 * @brief 初始化协程上下文（预分配）。
 *
 * @param ctx 上下文结构体指针。
 * @param stack_size 栈大小。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_init(coroutine_context_t* ctx, size_t stack_size);

/**
 * @brief 清理协程上下文。
 *
 * @param ctx 上下文结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_cleanup(coroutine_context_t* ctx);

/**
 * @brief 协程上下文切换。
 *
 * @param from 源上下文。
 * @param to 目标上下文。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_switch(coroutine_context_t* from, coroutine_context_t* to);

/**
 * @brief 让出协程。
 *
 * @param ctx 上下文结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_yield(coroutine_context_t* ctx);

/**
 * @brief 恢复协程。
 *
 * @param ctx 上下文结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_resume(coroutine_context_t* ctx);

/**
 * @brief 获取协程状态。
 *
 * @param ctx 上下文结构体指针。
 * @return coroutine_context_state_t 状态。
 */
NSERVER_API coroutine_context_state_t coroutine_context_get_state(coroutine_context_t* ctx);

/**
 * @brief 判断协程是否已完成。
 *
 * @param ctx 上下文结构体指针。
 * @return bool 是否已完成。
 */
NSERVER_API bool coroutine_context_is_finished(coroutine_context_t* ctx);

/**
 * @brief 获取协程上下文统计信息。
 *
 * @param ctx 上下文结构体指针。
 * @param stats 统计信息结构体指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError coroutine_context_get_stats(coroutine_context_t* ctx, coroutine_context_stats_t* stats);

/**
 * @brief 获取协程ID。
 *
 * @param ctx 上下文结构体指针。
 * @return uint64_t 协程ID。
 */
NSERVER_API uint64_t coroutine_context_get_id(coroutine_context_t* ctx);

#ifdef __cplusplus
}
#endif

#endif
