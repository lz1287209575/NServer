#include "condition.h"
#include <stdlib.h>

condition_t* condition_create(void) {
    condition_t* cond = (condition_t*)malloc(sizeof(condition_t));
    if (!cond) return NULL;

    if (platform_condition_init(&cond->cond) != NSERVER_OK) {
        free(cond);
        return NULL;
    }

    return cond;
}

void condition_destroy(condition_t* cond) {
    if (cond) {
        platform_condition_destroy(&cond->cond);
        free(cond);
    }
}

void condition_wait(condition_t* cond, mutex_t* mutex) {
    if (cond && mutex) {
        platform_condition_wait(&cond->cond, &mutex->mutex);
    }
}

bool condition_timedwait(condition_t* cond, mutex_t* mutex, uint64_t timeout_ms) {
    if (!cond || !mutex) return false;
    return platform_condition_timedwait(&cond->cond, &mutex->mutex, timeout_ms);
}

void condition_signal(condition_t* cond) {
    if (cond) {
        platform_condition_signal(&cond->cond);
    }
}

void condition_broadcast(condition_t* cond) {
    if (cond) {
        platform_condition_broadcast(&cond->cond);
    }
}

NServerError condition_init(condition_t* cond) {
    if (!cond) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }
    return platform_condition_init(&cond->cond);
}

void condition_deinit(condition_t* cond) {
    if (cond) {
        platform_condition_destroy(&cond->cond);
    }
}