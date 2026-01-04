#include "buffer_pool.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

NSERVER_API buffer_pool_t* buffer_pool_create(size_t buffer_size, size_t initial_buffers) {
    buffer_pool_config_t config;
    config.name[0] = '\0';
    config.buffer_size = buffer_size;
    config.initial_buffers = initial_buffers;
    config.max_buffers = SIZE_MAX;
    config.thread_safe = false;

    return buffer_pool_create_with_config(&config);
}

NSERVER_API buffer_pool_t* buffer_pool_create_with_config(const buffer_pool_config_t* config) {
    if (!config || config->buffer_size == 0) {
        return NULL;
    }

    buffer_pool_t* pool = (buffer_pool_t*)malloc(sizeof(buffer_pool_t));
    if (!pool) return NULL;

    memset(pool, 0, sizeof(buffer_pool_t));

    if (config->name[0] != '\0') {
        strncpy(pool->name, config->name, sizeof(pool->name) - 1);
    }

    pool->buffer_size = config->buffer_size;
    pool->initial_buffers = config->initial_buffers;
    pool->max_buffers = config->max_buffers;
    pool->current_buffers = 0;

    pool->buffers = (buffer_t*)calloc(config->initial_buffers, sizeof(buffer_t));
    if (!pool->buffers) {
        free(pool);
        return NULL;
    }

    for (size_t i = 0; i < config->initial_buffers; ++i) {
        buffer_t* buffer = &pool->buffers[i];

        buffer->data = malloc(config->buffer_size);
        if (!buffer->data) {
            for (size_t j = 0; j < i; ++j) {
                free(pool->buffers[j].data);
            }
            free(pool->buffers);
            free(pool);
            return NULL;
        }

        buffer->size = config->buffer_size;
        buffer->used = 0;
        buffer->in_use = false;
        buffer->next = pool->free_list;
        pool->free_list = buffer;
    }

    pool->current_buffers = config->initial_buffers;
    pool->total_allocs = 0;
    pool->total_frees = 0;
    pool->peak_used = 0;

    pool->thread_safe = config->thread_safe;
    if (pool->thread_safe) {
        if (mutex_init(&pool->mutex) != 0) {
            for (size_t i = 0; i < pool->current_buffers; ++i) {
                free(pool->buffers[i].data);
            }
            free(pool->buffers);
            free(pool);
            return NULL;
        }
    }

    return pool;
}

NSERVER_API void buffer_pool_destroy(buffer_pool_t* pool) {
    if (!pool) return;

    if (pool->thread_safe) {
        mutex_deinit(&pool->mutex);
    }

    for (size_t i = 0; i < pool->current_buffers; ++i) {
        free(pool->buffers[i].data);
    }

    free(pool->buffers);
    free(pool);
}

NSERVER_API buffer_t* buffer_pool_acquire(buffer_pool_t* pool) {
    if (!pool) return NULL;

    if (pool->thread_safe) {
        mutex_lock(&pool->mutex);
    }

    buffer_t* buffer = pool->free_list;
    if (!buffer) {
        if (buffer_pool_expand(pool, pool->initial_buffers / 2) != 0) {
            if (pool->thread_safe) {
                mutex_unlock(&pool->mutex);
            }
            return NULL;
        }
        buffer = pool->free_list;
    }

    pool->free_list = buffer->next;
    buffer->in_use = true;
    buffer->used = 0;

    pool->total_allocs++;

    size_t used_count = pool->current_buffers - (pool->free_list ? 0 : 0);
    if (used_count > pool->peak_used) {
        pool->peak_used = used_count;
    }

    if (pool->thread_safe) {
        mutex_unlock(&pool->mutex);
    }

    return buffer;
}

NSERVER_API buffer_t* buffer_pool_acquire_min(buffer_pool_t* pool, size_t min_size) {
    (void)min_size;
    return buffer_pool_acquire(pool);
}

NSERVER_API void buffer_pool_release(buffer_pool_t* pool, buffer_t* buffer) {
    if (!pool || !buffer) return;

    if (pool->thread_safe) {
        mutex_lock(&pool->mutex);
    }

    if (buffer < pool->buffers ||
        buffer >= pool->buffers + pool->current_buffers) {
        if (pool->thread_safe) {
            mutex_unlock(&pool->mutex);
        }
        return;
    }

    buffer->in_use = false;
    buffer->used = 0;
    buffer->next = pool->free_list;
    pool->free_list = buffer;

    pool->total_frees++;

    if (pool->thread_safe) {
        mutex_unlock(&pool->mutex);
    }
}

NSERVER_API NServerError buffer_pool_expand(buffer_pool_t* pool, size_t add_count) {
    if (!pool || add_count == 0) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    if (pool->thread_safe) {
        mutex_lock(&pool->mutex);
    }

    if (pool->current_buffers + add_count > pool->max_buffers) {
        if (pool->thread_safe) {
            mutex_unlock(&pool->mutex);
        }
        return NSERVER_ERROR_OUT_OF_MEMORY;
    }

    buffer_t* new_buffers = (buffer_t*)realloc(pool->buffers,
                                             (pool->current_buffers + add_count) *
                                             sizeof(buffer_t));
    if (!new_buffers) {
        if (pool->thread_safe) {
            mutex_unlock(&pool->mutex);
        }
        return NSERVER_ERROR_OUT_OF_MEMORY;
    }

    pool->buffers = new_buffers;

    for (size_t i = pool->current_buffers;
         i < pool->current_buffers + add_count; ++i) {
        buffer_t* buffer = &pool->buffers[i];

        buffer->data = malloc(pool->buffer_size);
        if (!buffer->data) {
            if (pool->thread_safe) {
                mutex_unlock(&pool->mutex);
            }
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }

        buffer->size = pool->buffer_size;
        buffer->used = 0;
        buffer->in_use = false;
        buffer->next = pool->free_list;
        pool->free_list = buffer;
    }

    pool->current_buffers += add_count;

    if (pool->thread_safe) {
        mutex_unlock(&pool->mutex);
    }

    return NSERVER_OK;
}

NSERVER_API NServerError buffer_pool_shrink(buffer_pool_t* pool) {
    (void)pool;
    return NSERVER_OK;
}

NSERVER_API size_t buffer_pool_get_free_count(const buffer_pool_t* pool) {
    if (!pool) return 0;

    size_t count = 0;
    buffer_t* buffer = pool->free_list;

    while (buffer) {
        count++;
        buffer = buffer->next;
    }

    return count;
}

NSERVER_API size_t buffer_pool_get_used_count(const buffer_pool_t* pool) {
    if (!pool) return 0;

    return pool->current_buffers - buffer_pool_get_free_count(pool);
}

NSERVER_API buffer_pool_stats_t buffer_pool_get_stats(const buffer_pool_t* pool) {
    buffer_pool_stats_t stats;
    memset(&stats, 0, sizeof(stats));

    if (!pool) return stats;

    if (pool->thread_safe) {
        mutex_lock((mutex_t*)&pool->mutex);
    }

    strncpy(stats.name, pool->name, sizeof(stats.name) - 1);
    stats.buffer_size = pool->buffer_size;
    stats.total_buffers = pool->current_buffers;
    stats.used_buffers = buffer_pool_get_used_count(pool);
    stats.free_buffers = buffer_pool_get_free_count(pool);
    stats.total_allocs = pool->total_allocs;
    stats.total_frees = pool->total_frees;
    stats.peak_used = pool->peak_used;

    if (pool->thread_safe) {
        mutex_unlock((mutex_t*)&pool->mutex);
    }

    return stats;
}

NSERVER_API void buffer_pool_set_thread_safe(buffer_pool_t* pool, bool safe) {
    if (!pool) return;
    pool->thread_safe = safe;
}

NSERVER_API bool buffer_pool_is_thread_safe(const buffer_pool_t* pool) {
    return pool ? pool->thread_safe : false;
}
