/**
 * @file coroutine.h
 * @brief 协程模块，提供协程支持，实现协作式多任务。
 */

#ifndef COROUTINE_H
#define COROUTINE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 协程状态枚举。
 */
typedef enum coroutine_state {
    COROUTINE_STATE_READY,
    COROUTINE_STATE_RUNNING,
    COROUTINE_STATE_SUSPENDED,
    COROUTINE_STATE_FINISHED,
    COROUTINE_STATE_ERROR
} coroutine_state_t;

/**
 * @brief 协程结构体。
 */
typedef struct coroutine {
    uint64_t id;
    coroutine_state_t state;
    void* stack_pointer;
    void* stack_base;
    uint64_t stack_size;
    void (*function)(struct coroutine*);
    void* arg;
    struct coroutine* caller;
    void* yield_value;
    void* result;
} coroutine_t;

/**
 * @brief 协程调度器结构体。
 */
typedef struct coroutine_scheduler {
    coroutine_t* current;
    coroutine_t* main;
    void* ready_queue;
    void* all_coroutines;
    uint64_t next_id;
    void* stack_pool;
    volatile bool running;
} coroutine_scheduler_t;

/**
 * @brief 协程等待组结构体。
 */
typedef struct wait_group {
    atomic_int_t counter;
    condition_t cond;
    mutex_t mutex;
} wait_group_t;

/**
 * @brief 协程通道结构体。
 */
typedef struct coroutine_channel {
    void** buffer;
    uint64_t capacity;
    uint64_t size;
    uint64_t head;
    uint64_t tail;
    mutex_t mutex;
    condition_t not_empty;
    condition_t not_full;
} coroutine_channel_t;

/**
 * @brief 协程锁结构体。
 */
typedef struct coroutine_lock {
    mutex_t mutex;
    coroutine_t* owner;
} coroutine_lock_t;

/**
 * @brief 创建协程。
 *
 * @param func 协程函数。
 * @param arg 参数。
 * @param stack_size 栈大小。
 * @return coroutine_t* 协程指针，失败返回NULL。
 */
NSERVER_API coroutine_t* coroutine_create(void (*func)(coroutine_t*), void* arg, uint64_t stack_size);

/**
 * @brief 创建协程（默认栈大小）。
 *
 * @param func 协程函数。
 * @param arg 参数。
 * @return coroutine_t* 协程指针，失败返回NULL。
 */
NSERVER_API coroutine_t* coroutine_create_default(void (*func)(coroutine_t*), void* arg);

/**
 * @brief 销毁协程。
 *
 * @param co 协程指针。
 */
NSERVER_API void coroutine_destroy(coroutine_t* co);

/**
 * @brief 让出协程（对称协程）。
 *
 * @param co 协程指针。
 */
NSERVER_API void coroutine_yield(coroutine_t* co);

/**
 * @brief 让出协程（带值）。
 *
 * @param co 协程指针。
 * @param value 值。
 */
NSERVER_API void coroutine_yield_value(coroutine_t* co, void* value);

/**
 * @brief 恢复协程（对称协程）。
 *
 * @param co 协程指针。
 */
NSERVER_API void coroutine_resume(coroutine_t* co);

/**
 * @brief 获取让出值。
 *
 * @param co 协程指针。
 * @return void* 让出值。
 */
NSERVER_API void* coroutine_get_yield_value(coroutine_t* co);

/**
 * @brief 设置结果。
 *
 * @param co 协程指针。
 * @param result 结果。
 */
NSERVER_API void coroutine_set_result(coroutine_t* co, void* result);

/**
 * @brief 创建协程调度器。
 *
 * @return coroutine_scheduler_t* 调度器指针，失败返回NULL。
 */
NSERVER_API coroutine_scheduler_t* coroutine_scheduler_create(void);

/**
 * @brief 销毁协程调度器。
 *
 * @param scheduler 调度器指针。
 */
NSERVER_API void coroutine_scheduler_destroy(coroutine_scheduler_t* scheduler);

/**
 * @brief 添加协程到调度器。
 *
 * @param scheduler 调度器指针。
 * @param co 协程指针。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int coroutine_schedule(coroutine_scheduler_t* scheduler, coroutine_t* co);

/**
 * @brief 运行调度器（阻塞，直到所有协程完成）。
 *
 * @param scheduler 调度器指针。
 */
NSERVER_API void coroutine_scheduler_run(coroutine_scheduler_t* scheduler);

/**
 * @brief 运行一次（非阻塞）。
 *
 * @param scheduler 调度器指针。
 */
NSERVER_API void coroutine_scheduler_run_once(coroutine_scheduler_t* scheduler);

/**
 * @brief 停止调度器。
 *
 * @param scheduler 调度器指针。
 */
NSERVER_API void coroutine_scheduler_stop(coroutine_scheduler_t* scheduler);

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
 * @brief 等待（计数为0）。
 *
 * @param wg 等待组指针。
 */
NSERVER_API void wait_group_wait(wait_group_t* wg);

/**
 * @brief 完成一个任务。
 *
 * @param wg 等待组指针。
 */
NSERVER_API void wait_group_done(wait_group_t* wg);

/**
 * @brief 创建协程通道。
 *
 * @param capacity 容量。
 * @return coroutine_channel_t* 通道指针，失败返回NULL。
 */
NSERVER_API coroutine_channel_t* channel_create(uint64_t capacity);

/**
 * @brief 销毁协程通道。
 *
 * @param ch 通道指针。
 */
NSERVER_API void channel_destroy(coroutine_channel_t* ch);

/**
 * @brief 发送（阻塞）。
 *
 * @param ch 通道指针。
 * @param value 值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int channel_send(coroutine_channel_t* ch, void* value);

/**
 * @brief 发送（非阻塞）。
 *
 * @param ch 通道指针。
 * @param value 值。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int channel_try_send(coroutine_channel_t* ch, void* value);

/**
 * @brief 接收（阻塞）。
 *
 * @param ch 通道指针。
 * @return void* 值。
 */
NSERVER_API void* channel_receive(coroutine_channel_t* ch);

/**
 * @brief 接收（非阻塞）。
 *
 * @param ch 通道指针。
 * @param value 值指针。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int channel_try_receive(coroutine_channel_t* ch, void** value);

/**
 * @brief 创建协程锁。
 *
 * @return coroutine_lock_t* 锁指针，失败返回NULL。
 */
NSERVER_API coroutine_lock_t* coroutine_lock_create(void);

/**
 * @brief 销毁协程锁。
 *
 * @param lock 锁指针。
 */
NSERVER_API void coroutine_lock_destroy(coroutine_lock_t* lock);

/**
 * @brief 加锁。
 *
 * @param lock 锁指针。
 */
NSERVER_API void coroutine_lock_acquire(coroutine_lock_t* lock);

/**
 * @brief 解锁。
 *
 * @param lock 锁指针。
 */
NSERVER_API void coroutine_lock_release(coroutine_lock_t* lock);

#ifdef __cplusplus
}
#endif

#endif
