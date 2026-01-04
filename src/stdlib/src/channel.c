#include "channel.h"
#include <stdlib.h>
#include <string.h>

static const char* g_default_channel_name = "channel";

NSERVER_API NServerError channel_create(channel_t* ch, size_t capacity, 
                                   size_t element_size, const char* name) {
    if (!ch || element_size == 0) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    memset(ch, 0, sizeof(channel_t));

    ch->capacity = capacity;
    ch->size = 0;
    ch->element_size = element_size;
    ch->is_closed = false;
    ch->total_sends = 0;
    ch->total_receives = 0;

    if (name && name[0] != '\0') {
        strncpy(ch->name, name, sizeof(ch->name) - 1);
    } else {
        strncpy(ch->name, g_default_channel_name, sizeof(ch->name) - 1);
    }

    if (capacity > 0) {
        ch->buffer = malloc(capacity * element_size);
        if (!ch->buffer) {
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }
        memset(ch->buffer, 0, capacity * element_size);
    }

    if (mutex_init(&ch->mutex) != 0) {
        free(ch->buffer);
        return NSERVER_ERROR;
    }

    if (condition_init(&ch->send_cond) != 0) {
        mutex_deinit(&ch->mutex);
        free(ch->buffer);
        return NSERVER_ERROR;
    }

    if (condition_init(&ch->recv_cond) != 0) {
        condition_deinit(&ch->send_cond);
        mutex_deinit(&ch->mutex);
        free(ch->buffer);
        return NSERVER_ERROR;
    }

    return NSERVER_OK;
}

NSERVER_API NServerError channel_destroy(channel_t* ch) {
    if (!ch) return NSERVER_ERROR_INVALID_ARGUMENT;

    condition_deinit(&ch->recv_cond);
    condition_deinit(&ch->send_cond);
    mutex_deinit(&ch->mutex);

    free(ch->buffer);
    ch->buffer = NULL;

    return NSERVER_OK;
}

NSERVER_API NServerError channel_send(channel_t* ch, void* data) {
    if (!ch || !data) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    if (ch->is_closed) {
        return NSERVER_ERROR_INVALID_STATE;
    }

    mutex_lock(&ch->mutex);

    while (ch->size >= ch->capacity && !ch->is_closed) {
        condition_wait(&ch->send_cond, &ch->mutex);
    }

    if (ch->is_closed) {
        mutex_unlock(&ch->mutex);
        return NSERVER_ERROR_CANCELLED;
    }

    char* dest = (char*)ch->buffer + ch->size * ch->element_size;
    memcpy(dest, data, ch->element_size);
    ch->size++;
    ch->total_sends++;

    condition_signal(&ch->recv_cond);
    mutex_unlock(&ch->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError channel_recv(channel_t* ch, void* data) {
    if (!ch || !data) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&ch->mutex);

    while (ch->size == 0 && !ch->is_closed) {
        condition_wait(&ch->recv_cond, &ch->mutex);
    }

    if (ch->is_closed && ch->size == 0) {
        mutex_unlock(&ch->mutex);
        return NSERVER_ERROR_CANCELLED;
    }

    const char* src = (const char*)ch->buffer + (ch->size - 1) * ch->element_size;
    memcpy(data, src, ch->element_size);
    ch->size--;
    ch->total_receives++;

    condition_signal(&ch->send_cond);
    mutex_unlock(&ch->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError channel_send_timeout(channel_t* ch, void* data, int64_t timeout_ms) {
    (void)timeout_ms;
    return channel_send(ch, data);
}

NSERVER_API NServerError channel_recv_timeout(channel_t* ch, void* data, int64_t timeout_ms) {
    (void)timeout_ms;
    return channel_recv(ch, data);
}

NSERVER_API NServerError channel_try_send(channel_t* ch, void* data) {
    if (!ch || !data) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    if (ch->is_closed) {
        return NSERVER_ERROR_INVALID_STATE;
    }

    mutex_lock(&ch->mutex);

    if (ch->size >= ch->capacity) {
        mutex_unlock(&ch->mutex);
        return NSERVER_ERROR_BUFFER_FULL;
    }

    char* dest = (char*)ch->buffer + ch->size * ch->element_size;
    memcpy(dest, data, ch->element_size);
    ch->size++;
    ch->total_sends++;

    condition_signal(&ch->recv_cond);
    mutex_unlock(&ch->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError channel_try_recv(channel_t* ch, void* data) {
    if (!ch || !data) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock(&ch->mutex);

    if (ch->size == 0) {
        mutex_unlock(&ch->mutex);
        return NSERVER_ERROR_BUFFER_EMPTY;
    }

    const char* src = (const char*)ch->buffer + (ch->size - 1) * ch->element_size;
    memcpy(data, src, ch->element_size);
    ch->size--;
    ch->total_receives++;

    condition_signal(&ch->send_cond);
    mutex_unlock(&ch->mutex);

    return NSERVER_OK;
}

NSERVER_API NServerError channel_close(channel_t* ch) {
    if (!ch) return NSERVER_ERROR_INVALID_ARGUMENT;

    mutex_lock(&ch->mutex);
    ch->is_closed = true;
    condition_broadcast(&ch->send_cond);
    condition_broadcast(&ch->recv_cond);
    mutex_unlock(&ch->mutex);

    return NSERVER_OK;
}

NSERVER_API bool channel_is_closed(const channel_t* ch) {
    return ch ? ch->is_closed : false;
}

NSERVER_API NServerError channel_get_stats(const channel_t* ch, channel_stats_t* stats) {
    if (!ch || !stats) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    mutex_lock((mutex_t*)&ch->mutex);

    stats->capacity = ch->capacity;
    stats->size = ch->size;
    stats->is_closed = ch->is_closed;
    stats->total_sends = ch->total_sends;
    stats->total_receives = ch->total_receives;
    stats->send_count = ch->total_sends;
    stats->receive_count = ch->total_receives;

    mutex_unlock((mutex_t*)&ch->mutex);

    return NSERVER_OK;
}
