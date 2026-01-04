#include "thread_pool.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void* worker_thread_func(void* arg);

NSERVER_API thread_pool_t* thread_pool_create(size_t thread_count) {
    if (thread_count == 0) {
        thread_count = 4;
    }

    thread_pool_t* pool = (thread_pool_t*)malloc(sizeof(thread_pool_t));
    if (!pool) return NULL;

    memset(pool, 0, sizeof(thread_pool_t));

    pool->thread_count = thread_count;
    pool->task_queue_head = NULL;
    pool->task_queue_tail = NULL;
    pool->queue_size = 0;
    pool->shutdown = false;

    if (mutex_init(&pool->queue_mutex) != 0) {
        free(pool);
        return NULL;
    }

    if (condition_init(&pool->queue_cond) != 0) {
        mutex_destroy(&pool->queue_mutex);
        free(pool);
        return NULL;
    }

    pool->threads = (thread_t*)malloc(thread_count * sizeof(thread_t));
    if (!pool->threads) {
        mutex_destroy(&pool->queue_cond);
        mutex_destroy(&pool->queue_mutex);
        free(pool);
        return NULL;
    }

    for (size_t i = 0; i < thread_count; ++i) {
        if (thread_create(&pool->threads[i], worker_thread_func, pool) != 0) {
            continue;
        }
    }

    return pool;
}

static void* worker_thread_func(void* arg) {
    thread_pool_t* pool = (thread_pool_t*)arg;

    while (1) {
        mutex_lock(&pool->queue_mutex);

        while (pool->task_queue_head == NULL && !pool->shutdown) {
            condition_wait(&pool->queue_cond, &pool->queue_mutex);
        }

        if (pool->shutdown && pool->task_queue_head == NULL) {
            mutex_unlock(&pool->queue_mutex);
            break;
        }

        task_t* task = pool->task_queue_head;
        pool->task_queue_head = task->next;
        if (!pool->task_queue_head) {
            pool->task_queue_tail = NULL;
        }
        pool->queue_size--;

        mutex_unlock(&pool->queue_mutex);

        task->func(task->arg);

        free(task);
    }

    return NULL;
}

NSERVER_API void thread_pool_destroy(thread_pool_t* pool) {
    if (!pool) return;

    pool->shutdown = true;

    condition_broadcast(&pool->queue_cond);
    mutex_destroy(&pool->queue_cond);

    for (size_t i = 0; i < pool->thread_count; ++i) {
        thread_join(&pool->threads[i]);
    }

    free(pool->threads);
    mutex_destroy(&pool->queue_mutex);

    while (pool->task_queue_head) {
        task_t* task = pool->task_queue_head;
        pool->task_queue_head = task->next;
        free(task);
    }

    free(pool);
}

NSERVER_API NServerError thread_pool_submit(thread_pool_t* pool, task_func_t func, void* arg) {
    if (!pool || !func) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    task_t* task = (task_t*)malloc(sizeof(task_t));
    if (!task) {
        return NSERVER_ERROR_OUT_OF_MEMORY;
    }

    task->func = func;
    task->arg = arg;
    task->next = NULL;

    mutex_lock(&pool->queue_mutex);

    if (pool->task_queue_tail == NULL) {
        pool->task_queue_head = task;
        pool->task_queue_tail = task;
    } else {
        pool->task_queue_tail->next = task;
        pool->task_queue_tail = task;
    }

    pool->queue_size++;

    condition_signal(&pool->queue_cond);
    mutex_unlock(&pool->queue_mutex);

    return NSERVER_OK;
}

NSERVER_API void thread_pool_wait_all(thread_pool_t* pool) {
    if (!pool) return;

    while (pool->queue_size > 0) {
        thread_yield();
    }
}

NSERVER_API size_t thread_pool_get_thread_count(const thread_pool_t* pool) {
    return pool ? pool->thread_count : 0;
}

NSERVER_API size_t thread_pool_get_queue_size(const thread_pool_t* pool) {
    return pool ? pool->queue_size : 0;
}
