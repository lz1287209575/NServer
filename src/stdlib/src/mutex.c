#include "mutex.h"
#include <stdlib.h>

mutex_t* mutex_create(void) {
    mutex_t* mutex = (mutex_t*)malloc(sizeof(mutex_t));
    if (!mutex) return NULL;
    
    if (platform_mutex_init(&mutex->mutex) != NSERVER_OK) {
        free(mutex);
        return NULL;
    }
    
    return mutex;
}

void mutex_destroy(mutex_t* mutex) {
    if (mutex) {
        platform_mutex_destroy(&mutex->mutex);
        free(mutex);
    }
}

void mutex_lock(mutex_t* mutex) {
    if (mutex) {
        platform_mutex_lock(&mutex->mutex);
    }
}

bool mutex_trylock(mutex_t* mutex) {
    if (!mutex) return false;
    return platform_mutex_trylock(&mutex->mutex);
}

void mutex_unlock(mutex_t* mutex) {
    if (mutex) {
        platform_mutex_unlock(&mutex->mutex);
    }
}

NServerError mutex_init(mutex_t* mutex) {
    if (!mutex) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }
    return platform_mutex_init(&mutex->mutex);
}

void mutex_deinit(mutex_t* mutex) {
    if (mutex) {
        platform_mutex_destroy(&mutex->mutex);
    }
}

lock_guard_t lock_guard_create(mutex_t* mutex) {
    lock_guard_t guard;
    guard.mutex = mutex;
    mutex_lock(mutex);
    return guard;
}

void lock_guard_destroy(lock_guard_t* guard) {
    if (guard && guard->mutex) {
        mutex_unlock(guard->mutex);
        guard->mutex = NULL;
    }
}
