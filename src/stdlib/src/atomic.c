#include "atomic.h"

void atomic_int32_init(atomic_int32_t* a, int32_t value) {
    if (!a) {
        return;
    }
    a->value = value;
}

void atomic_int64_init(atomic_int64_t* a, int64_t value) {
    if (!a) {
        return;
    }
    a->value = value;
}

void atomic_ptr_init(atomic_ptr_t* a, void* ptr) {
    if (!a) {
        return;
    }
    a->ptr = (uintptr_t)ptr;
}

int32_t atomic_int32_load(const atomic_int32_t* a) {
    if (!a) {
        return 0;
    }
    return atomic_load_explicit(&a->value, memory_order_seq_cst);
}

int64_t atomic_int64_load(const atomic_int64_t* a) {
    if (!a) {
        return 0;
    }
    return atomic_load_explicit(&a->value, memory_order_seq_cst);
}

void* atomic_ptr_load(const atomic_ptr_t* a) {
    if (!a) {
        return NULL;
    }
    return (void*)atomic_load_explicit(&a->ptr, memory_order_seq_cst);
}

void atomic_int32_store(atomic_int32_t* a, int32_t value) {
    if (!a) {
        return;
    }
    atomic_store_explicit(&a->value, value, memory_order_seq_cst);
}

void atomic_int64_store(atomic_int64_t* a, int64_t value) {
    if (!a) {
        return;
    }
    atomic_store_explicit(&a->value, value, memory_order_seq_cst);
}

void atomic_ptr_store(atomic_ptr_t* a, void* ptr) {
    if (!a) {
        return;
    }
    atomic_store_explicit(&a->ptr, (uintptr_t)ptr, memory_order_seq_cst);
}

int32_t atomic_int32_fetch_add(atomic_int32_t* a, int32_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_add_explicit(&a->value, delta, memory_order_seq_cst);
}

int64_t atomic_int64_fetch_add(atomic_int64_t* a, int64_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_add_explicit(&a->value, delta, memory_order_seq_cst);
}

int32_t atomic_int32_fetch_sub(atomic_int32_t* a, int32_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_sub_explicit(&a->value, delta, memory_order_seq_cst);
}

int64_t atomic_int64_fetch_sub(atomic_int64_t* a, int64_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_sub_explicit(&a->value, delta, memory_order_seq_cst);
}

int32_t atomic_int32_add_fetch(atomic_int32_t* a, int32_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_add_explicit(&a->value, delta, memory_order_seq_cst) + delta;
}

int64_t atomic_int64_add_fetch(atomic_int64_t* a, int64_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_add_explicit(&a->value, delta, memory_order_seq_cst) + delta;
}

int32_t atomic_int32_sub_fetch(atomic_int32_t* a, int32_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_sub_explicit(&a->value, delta, memory_order_seq_cst) - delta;
}

int64_t atomic_int64_sub_fetch(atomic_int64_t* a, int64_t delta) {
    if (!a) {
        return 0;
    }
    return atomic_fetch_sub_explicit(&a->value, delta, memory_order_seq_cst) - delta;
}

int32_t atomic_int32_compare_exchange(atomic_int32_t* a, int32_t* expected, int32_t desired) {
    if (!a || !expected) {
        return 0;
    }
    atomic_compare_exchange_strong_explicit(&a->value, expected, desired, memory_order_seq_cst, memory_order_seq_cst);
    return *expected;
}

int64_t atomic_int64_compare_exchange(atomic_int64_t* a, int64_t* expected, int64_t desired) {
    if (!a || !expected) {
        return 0;
    }
    atomic_compare_exchange_strong_explicit(&a->value, expected, desired, memory_order_seq_cst, memory_order_seq_cst);
    return *expected;
}

void* atomic_ptr_compare_exchange(atomic_ptr_t* a, void** expected, void* desired) {
    if (!a || !expected) {
        return NULL;
    }
    atomic_compare_exchange_strong_explicit(&a->ptr, (uintptr_t*)expected, (uintptr_t)desired, memory_order_seq_cst, memory_order_seq_cst);
    return *expected;
}

bool atomic_int32_cas(atomic_int32_t* a, int32_t expected, int32_t desired) {
    if (!a) {
        return false;
    }
    int32_t exp = expected;
    return atomic_compare_exchange_strong_explicit(&a->value, &exp, desired, memory_order_seq_cst, memory_order_seq_cst);
}

bool atomic_int64_cas(atomic_int64_t* a, int64_t expected, int64_t desired) {
    if (!a) {
        return false;
    }
    int64_t exp = expected;
    return atomic_compare_exchange_strong_explicit(&a->value, &exp, desired, memory_order_seq_cst, memory_order_seq_cst);
}

bool atomic_ptr_cas(atomic_ptr_t* a, void* expected, void* desired) {
    if (!a) {
        return false;
    }
    uintptr_t exp = (uintptr_t)expected;
    return atomic_compare_exchange_strong_explicit(&a->ptr, &exp, (uintptr_t)desired, memory_order_seq_cst, memory_order_seq_cst);
}

void atomic_thread_fence_acquire(void) {
    atomic_thread_fence(memory_order_acquire);
}

void atomic_thread_fence_release(void) {
    atomic_thread_fence(memory_order_release);
}

void atomic_thread_fence_full(void) {
    atomic_thread_fence(memory_order_seq_cst);
}

void atomic_int_init(atomic_int_t* a, int value) {
    atomic_int32_init(a, (int32_t)value);
}

int atomic_int_inc(atomic_int_t* a) {
    return (int)atomic_int32_add_fetch(a, 1);
}

int atomic_int_dec(atomic_int_t* a) {
    return (int)atomic_int32_sub_fetch(a, 1);
}