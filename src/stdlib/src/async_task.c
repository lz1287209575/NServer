#include "async_task.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static atomic_int64_t g_next_task_id;

static void init_task_id(void) __attribute__((constructor));
static void init_task_id(void) {
    atomic_int64_init(&g_next_task_id, 0);
}

NSERVER_API NServerError async_task_init(async_task_t* task, async_task_func_t func, 
                                         void* arg, size_t result_size, const char* name) {
    if (!task || !func) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    memset(task, 0, sizeof(async_task_t));

    task->task_id = (uint64_t)atomic_int64_fetch_add(&g_next_task_id, 1);
    task->func = func;
    task->arg = arg;
    task->result = NULL;
    task->result_size = result_size;
    task->state = ASYNC_TASK_PENDING;
    task->priority = 0;
    task->submit_time = 0;
    task->start_time = 0;
    task->finish_time = 0;
    task->is_cancelled = false;

    if (result_size > 0) {
        task->result = malloc(result_size);
        if (!task->result) {
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }
        memset(task->result, 0, result_size);
    }

    mutex_init(&task->mutex);
    condition_init(&task->cond);
    atomic_int_init(&task->ref_count, 1);

    (void)name;

    return NSERVER_OK;
}

NSERVER_API NServerError async_task_cleanup(async_task_t* task) {
    if (!task) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    task->is_cancelled = true;
    condition_broadcast(&task->cond);
    mutex_deinit(&task->mutex);
    condition_deinit(&task->cond);

    if (task->result) {
        free(task->result);
        task->result = NULL;
    }

    return NSERVER_OK;
}

NSERVER_API NServerError async_task_execute(async_task_t* task) {
    if (!task || !task->func) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&task->mutex);

    if (task->state != ASYNC_TASK_PENDING) {
        mutex_unlock(&task->mutex);
        return NSERVER_ERROR_INVALID_STATE;
    }

    task->state = ASYNC_TASK_RUNNING;
    task->start_time = 0;
    task->finish_time = 0;
    condition_broadcast(&task->cond);

    mutex_unlock(&task->mutex);

    task->func(task->arg, task->result);

    mutex_lock(&task->mutex);

    if (!task->is_cancelled) {
        task->state = ASYNC_TASK_COMPLETED;
    } else {
        task->state = ASYNC_TASK_CANCELLED;
    }

    task->finish_time = 0;
    condition_broadcast(&task->cond);

    mutex_unlock(&task->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError async_task_cancel(async_task_t* task) {
    if (!task) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&task->mutex);

    if (task->state == ASYNC_TASK_COMPLETED) {
        mutex_unlock(&task->mutex);
        return NSERVER_ERROR_INVALID_STATE;
    }

    task->is_cancelled = true;
    task->state = ASYNC_TASK_CANCELLED;
    condition_broadcast(&task->cond);

    mutex_unlock(&task->mutex);

    return NSERVER_OK;
}

NSERVER_API async_task_state_t async_task_get_state(const async_task_t* task) {
    if (!task) {
        return ASYNC_TASK_PENDING;
    }

    mutex_lock((mutex_t*)&task->mutex);
    async_task_state_t state = task->state;
    mutex_unlock((mutex_t*)&task->mutex);

    return state;
}

NSERVER_API NServerError async_task_wait(async_task_t* task, int64_t timeout_ms) {
    if (!task) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&task->mutex);

    while (task->state != ASYNC_TASK_COMPLETED &&
           task->state != ASYNC_TASK_FAILED &&
           task->state != ASYNC_TASK_CANCELLED &&
           !task->is_cancelled) {

        bool success = condition_timedwait(&task->cond, &task->mutex, timeout_ms);
        if (!success) {
            mutex_unlock(&task->mutex);
            return NSERVER_ERROR_TIMEOUT;
        }
    }

    mutex_unlock(&task->mutex);

    return NSERVER_OK;
}

NSERVER_API void* async_task_get_result(async_task_t* task) {
    if (!task) {
        return NULL;
    }

    return task->result;
}

NSERVER_API NServerError async_task_get_stats(const async_task_t* task, async_task_stats_t* stats) {
    if (!task || !stats) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock((mutex_t*)&task->mutex);

    stats->state = task->state;
    stats->priority = task->priority;
    stats->is_cancelled = task->is_cancelled;

    if (task->finish_time > 0 && task->start_time > 0) {
        stats->run_time_ms = task->finish_time - task->start_time;
        stats->wait_time_ms = task->start_time - task->submit_time;
    } else {
        stats->run_time_ms = 0;
        stats->wait_time_ms = 0;
    }

    mutex_unlock((mutex_t*)&task->mutex);

    return NSERVER_OK;
}

NSERVER_API uint64_t async_task_get_id(const async_task_t* task) {
    if (!task) {
        return 0;
    }

    return task->task_id;
}
