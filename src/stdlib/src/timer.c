#include "timer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static atomic_uint64_t g_next_timer_id = 1;
static hash_map_t* g_timer_registry = NULL;

static timer_t* find_timer_by_id(timer_id_t timer_id) {
    if (!g_timer_registry) return NULL;
    
    timer_id_t key = timer_id;
    void** ptr = hash_map_get(g_timer_registry, &key);
    return ptr ? (timer_t*)*ptr : NULL;
}

static void register_timer(timer_t* timer) {
    if (!g_timer_registry) {
        g_timer_registry = hash_map_create(sizeof(timer_id_t), sizeof(timer_t*), 
                                              (hash_func_t)&timer_id_hash, 
                                              (hash_cmp_func_t)&timer_id_cmp);
    }
    
    if (g_timer_registry) {
        hash_map_put(g_timer_registry, &timer->timer_id, &timer);
    }
}

static void unregister_timer(timer_id_t timer_id) {
    if (g_timer_registry) {
        hash_map_remove(g_timer_registry, &timer_id);
    }
}

NSERVER_API timer_id_t timer_create(timer_config_t* config) {
    if (!config) return INVALID_TIMER_ID;

    timer_t* timer = (timer_t*)calloc(1, sizeof(timer_t));
    if (!timer) return INVALID_TIMER_ID;

    timer->type = config->type;
    timer->state = TIMER_STATE_STOPPED;
    timer->timer_id = (timer_id_t)atomic_uint64_fetch_and_add(&g_next_timer_id, 1);
    timer->interval_ms = config->interval_ms;
    timer->initial_delay_ms = config->initial_delay_ms;
    timer->next_fire_time = 0;
    timer->start_time = 0;
    timer->fire_count = 0;
    timer->callback = NULL;
    timer->user_data = NULL;
    timer->is_active = false;
    timer->auto_reset = config->auto_reset;

    if (mutex_init(&timer->mutex) != 0) {
        free(timer);
        return INVALID_TIMER_ID;
    }

    register_timer(timer);

    return timer->timer_id;
}

NSERVER_API NServerError timer_destroy(timer_id_t timer_id) {
    if (timer_id == INVALID_TIMER_ID) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) {
        return NSERVER_ERROR_NOT_FOUND;
    }

    timer_stop(timer_id);

    mutex_destroy(&timer->mutex);
    unregister_timer(timer_id);

    free(timer);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_start(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    if (timer->state != TIMER_STATE_STOPPED) {
        mutex_unlock(&timer->mutex);
        return NSERVER_ERROR_INVALID_STATE;
    }

    timer->state = TIMER_STATE_RUNNING;
    timer->start_time = 0;
    timer->is_active = true;
    timer->next_fire_time = timer->initial_delay_ms;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_stop(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    timer->state = TIMER_STATE_STOPPED;
    timer->is_active = false;
    timer->next_fire_time = 0;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_pause(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    if (timer->state != TIMER_STATE_RUNNING) {
        mutex_unlock(&timer->mutex);
        return NSERVER_ERROR_INVALID_STATE;
    }

    timer->state = TIMER_STATE_PAUSED;
    timer->is_active = false;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_resume(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    if (timer->state != TIMER_STATE_PAUSED) {
        mutex_unlock(&timer->mutex);
        return NSERVER_ERROR_INVALID_STATE;
    }

    timer->state = TIMER_STATE_RUNNING;
    timer->is_active = true;
    timer->next_fire_time += timer->interval_ms;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_reset(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    timer->start_time = 0;
    timer->finish_time = 0;
    timer->fire_count = 0;
    timer->next_fire_time = timer->initial_delay_ms;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_set_callback(timer_id_t timer_id, timer_callback_t callback, void* user_data) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);
    timer->callback = callback;
    timer->user_data = user_data;
    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API timer_callback_t timer_get_callback(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->callback : NULL;
}

NSERVER_API void* timer_get_user_data(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->user_data : NULL;
}

NSERVER_API timer_state_t timer_get_state(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->state : TIMER_STATE_STOPPED;
}

NSERVER_API timer_type_t timer_get_type(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->type : TIMER_TYPE_ONESHOT;
}

NSERVER_API int64_t timer_get_fire_count(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->fire_count : 0;
}

NSERVER_API NServerError timer_get_stats(timer_id_t timer_id, timer_stats_t* stats) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer || !stats) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&timer->mutex);

    stats->state = timer->state;
    stats->interval_ms = timer->interval_ms;
    stats->total_fire_count = timer->fire_count;
    stats->total_run_time_ms = timer->finish_time - timer->start_time;
    stats->avg_fire_interval_ms = 0.0;
    stats->min_fire_interval_ms = 0;
    stats->max_fire_interval_ms = 0;
    stats->last_fire_time = timer->finish_time;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API int64_t timer_get_next_fire_time(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->next_fire_time : 0;
}

NSERVER_API bool timer_is_active(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->is_active : false;
}

NSERVER_API NServerError timer_set_interval(timer_id_t timer_id, int64_t interval_ms) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);
    timer->interval_ms = interval_ms;
    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API int64_t timer_get_interval(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    return timer ? timer->interval_ms : 0;
}

NSERVER_API NServerError timer_set_initial_delay(timer_id_t timer_id, int64_t delay_ms) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);
    timer->initial_delay_ms = delay_ms;
    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_set_auto_reset(timer_id_t timer_id, bool auto_reset) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);
    timer->auto_reset = auto_reset;
    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_reconfigure(timer_id_t timer_id, timer_config_t* config) {
    if (!config) return NSERVER_ERROR_INVALID_ARGUMENT;

    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    mutex_lock(&timer->mutex);

    timer->type = config->type;
    timer->interval_ms = config->interval_ms;
    timer->initial_delay_ms = config->initial_delay_ms;
    timer->auto_reset = config->auto_reset;

    mutex_unlock(&timer->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError timer_fire_now(timer_id_t timer_id) {
    timer_t* timer = find_timer_by_id(timer_id);
    if (!timer) return NSERVER_ERROR_NOT_FOUND;

    if (timer->callback) {
        timer->callback(timer->user_data);
    }

    return NSERVER_OK;
}

NSERVER_API NServerError timer_cancel(timer_id_t timer_id) {
    return timer_stop(timer_id);
}

NSERVER_API bool timer_is_expired(timer_id_t timer_id) {
    return timer_get_state(timer_id) == TIMER_STATE_EXPIRED;
}
