#include "wait_group.h"
#include <stdlib.h>

NSERVER_API wait_group_t* wait_group_create(void) {
    wait_group_t* wg = (wait_group_t*)malloc(sizeof(wait_group_t));
    if (!wg) return NULL;

    atomic_int_init(&wg->counter, 0);

    if (mutex_init(&wg->mutex) != 0) {
        free(wg);
        return NULL;
    }

    if (condition_init(&wg->cond) != 0) {
        mutex_destroy(&wg->mutex);
        free(wg);
        return NULL;
    }

    return wg;
}

NSERVER_API void wait_group_destroy(wait_group_t* wg) {
    if (!wg) return;

    condition_destroy(&wg->cond);
    mutex_destroy(&wg->mutex);
    free(wg);
}

NSERVER_API void wait_group_add(wait_group_t* wg, int delta) {
    if (!wg) return;

    atomic_int_add(&wg->counter, delta);
}

NSERVER_API void wait_group_done(wait_group_t* wg) {
    if (!wg) return;

    wait_group_add(wg, -1);
}

NSERVER_API void wait_group_wait(wait_group_t* wg) {
    if (!wg) return;

    while (atomic_int_load(&wg->counter) > 0) {
        condition_wait(&wg->cond, &wg->mutex);
    }
}
