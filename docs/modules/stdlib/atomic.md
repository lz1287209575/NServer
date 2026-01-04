# Atomic 模块设计文档

## 1. 模块概述

**模块名称**：Atomic
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/atomic.h`, `src/stdlib/src/atomic.c`
**职责**：提供原子操作，支持无锁编程

### 1.1 设计目标

- 无锁编程：支持CAS和原子操作
- 跨平台：支持Windows/Linux/macOS
- 高性能：低开销的原子操作
- 类型安全：强类型原子操作
- 内存序：支持内存序语义

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 原子操作 | 基础原子操作（读写、加减） |
| CAS操作 | 比较并交换 |
| 内存屏障 | 内存序控制 |
| 原子指针 | 原子指针操作 |

## 2. 数据结构设计

### 2.1 原子类型

```c
typedef volatile int32_t atomic_int32_t;
typedef volatile int64_t atomic_int64_t;
typedef volatile uint32_t atomic_uint32_t;
typedef volatile uint64_t atomic_uint64_t;
typedef volatile void* atomic_ptr_t;
```

### 2.2 内存序

```c
typedef enum MemoryOrder {
    MEMORY_ORDER_RELAXED = 0,      // 松散序
    MEMORY_ORDER_ACQUIRE,          // 获取语义
    MEMORY_ORDER_RELEASE,          // 释放语义
    MEMORY_ORDER_ACQ_REL,         // 获取+释放
    MEMORY_ORDER_SEQ_CST          // 顺序一致
} MemoryOrder_t;
```

### 2.3 CAS结果

```c
typedef struct AtomicCompareResult {
    bool success;                 // 是否成功
    int64_t old_value;            // 旧值
} AtomicCompareResult_t;
```

## 3. 核心接口设计

### 3.1 32位原子操作

```c
// 原子加载
int32_t atomic_load_int32(const volatile atomic_int32_t* ptr);
int32_t atomic_load_int32_explicit(const volatile atomic_int32_t* ptr,
                                        MemoryOrder_t order);

// 原子存储
void atomic_store_int32(volatile atomic_int32_t* ptr, int32_t value);
void atomic_store_int32_explicit(volatile atomic_int32_t* ptr,
                                      int32_t value,
                                      MemoryOrder_t order);

// 原子交换
int32_t atomic_exchange_int32(volatile atomic_int32_t* ptr, int32_t value);

// 原子比较并交换
bool atomic_compare_exchange_int32(volatile atomic_int32_t* ptr,
                                       int32_t expected,
                                       int32_t desired);
AtomicCompareResult_t atomic_compare_exchange_strong_int32(
    volatile atomic_int32_t* ptr,
    int32_t expected,
    int32_t desired);

// 原子加
int32_t atomic_fetch_add_int32(volatile atomic_int32_t* ptr, int32_t value);
int32_t atomic_add_fetch_int32(volatile atomic_int32_t* ptr, int32_t value);

// 原子减
int32_t atomic_fetch_sub_int32(volatile atomic_int32_t* ptr, int32_t value);
int32_t atomic_sub_fetch_int32(volatile atomic_int32_t* ptr, int32_t value);

// 原子位操作
int32_t atomic_fetch_and_int32(volatile atomic_int32_t* ptr, int32_t value);
int32_t atomic_fetch_or_int32(volatile atomic_int32_t* ptr, int32_t value);
int32_t atomic_fetch_xor_int32(volatile atomic_int32_t* ptr, int32_t value);
```

### 3.2 64位原子操作

```c
// 原子加载
int64_t atomic_load_int64(const volatile atomic_int64_t* ptr);
int64_t atomic_load_int64_explicit(const volatile atomic_int64_t* ptr,
                                        MemoryOrder_t order);

// 原子存储
void atomic_store_int64(volatile atomic_int64_t* ptr, int64_t value);
void atomic_store_int64_explicit(volatile atomic_int64_t* ptr,
                                      int64_t value,
                                      MemoryOrder_t order);

// 原子交换
int64_t atomic_exchange_int64(volatile atomic_int64_t* ptr, int64_t value);

// 原子比较并交换
bool atomic_compare_exchange_int64(volatile atomic_int64_t* ptr,
                                       int64_t expected,
                                       int64_t desired);
AtomicCompareResult_t atomic_compare_exchange_strong_int64(
    volatile atomic_int64_t* ptr,
    int64_t expected,
    int64_t desired);

// 原子加
int64_t atomic_fetch_add_int64(volatile atomic_int64_t* ptr, int64_t value);
int64_t atomic_add_fetch_int64(volatile atomic_int64_t* ptr, int64_t value);
```

### 3.3 指针原子操作

```c
// 原子加载指针
void* atomic_load_ptr(const volatile atomic_ptr_t* ptr);
void* atomic_load_ptr_explicit(const volatile atomic_ptr_t* ptr,
                                    MemoryOrder_t order);

// 原子存储指针
void atomic_store_ptr(volatile atomic_ptr_t* ptr, void* value);
void atomic_store_ptr_explicit(volatile atomic_ptr_t* ptr,
                                    void* value,
                                    MemoryOrder_t order);

// 原子交换指针
void* atomic_exchange_ptr(volatile atomic_ptr_t* ptr, void* value);

// 原子比较并交换指针
bool atomic_compare_exchange_ptr(volatile atomic_ptr_t* ptr,
                                     void* expected,
                                     void* desired);
AtomicCompareResult_t atomic_compare_exchange_strong_ptr(
    volatile atomic_ptr_t* ptr,
    void* expected,
    void* desired);
```

### 3.4 内存屏障

```c
// 编译器屏障
#define compiler_barrier() __asm__ __volatile__("" ::: "memory")

// 内存屏障
void memory_barrier(void);
void memory_barrier_acquire(void);
void memory_barrier_release(void);
void memory_barrier_seq_cst(void);
```

## 4. 架构设计

### 4.1 Atomic模块架构

```
┌─────────────────────────────────────────┐
│              Atomic Module             │
├─────────────────────────────────────────┤
│  Atomic Operations (32-bit)            │
│  - load/store/exchange                │
│  - compare_exchange                    │
│  - fetch_add/fetch_sub                │
│  - fetch_and/fetch_or/fetch_xor      │
├─────────────────────────────────────────┤
│  Atomic Operations (64-bit)            │
│  - load/store/exchange                │
│  - compare_exchange                    │
│  - fetch_add                           │
├─────────────────────────────────────────┤
│  Atomic Pointer Operations              │
│  - load/store/exchange                │
│  - compare_exchange                    │
├─────────────────────────────────────────┤
│  Memory Barrier                         │
│  - compiler/memory barrier            │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
Platform Intrinsics  Compiler Intrinsics
（CPU指令）        （编译器内置）
```

### 4.2 CAS操作流程

```
atomic_compare_exchange(ptr, expected, desired)
        │
        ├─> 加载当前值
        │     old = *ptr
        │
        ├─> 比较旧值
        │     old == expected?
        │     ├─> Yes ──> CAS成功
        │     │          │
        │     │          ├─> *ptr = desired
        │     │          │
        │     │          └─> return true
        │     │
        │     └─> No ──> CAS失败
        │                │
        │                ├─> 返回false
        │                └─> old_value (actual)
        │
        └─> return (success, old_value)
```

### 4.3 内存序语义

```
Memory Order Hierarchy:

SEQ_CST (最严格）
    ├─> ACQ_REL (获取+释放)
    │        ├─> ACQUIRE (获取)
    │        │        └─> Load操作
    │        │
    │        └─> RELEASE (释放)
    │                 └─> Store操作
    │
    └─> RELAXED (最松散)

示例:
Thread 1                 Thread 2
    │                       │
    │ x = 1                 │
    │ store_relaxed(x)     │
    │                       │
    │ store_release(f)     │ load_acquire(f)
    │                       │
    │                       │ if (f == 1) {
    │                       │     // 保证看到x=1
    │                       │     assert(x == 1)
    │                       │ }
```

## 5. 实现细节

### 5.1 平台抽象

```c
#ifdef _WIN32
    #include <windows.h>
    #include <intrin.h>

    // Windows原子操作使用Interlocked*函数
    #define ATOMIC_INT32(ptr) ((LONG volatile*)(ptr))
    #define ATOMIC_INT64(ptr) ((LONGLONG volatile*)(ptr))
    #define ATOMIC_PTR(ptr) ((PVOID volatile*)(ptr))

#elif defined(__GNUC__) || defined(__clang__)
    // GCC/Clang使用__atomic builtin
    #define ATOMIC_INT32(ptr) ((int32_t volatile*)(ptr))
    #define ATOMIC_INT64(ptr) ((int64_t volatile*)(ptr))
    #define ATOMIC_PTR(ptr) ((void* volatile*)(ptr))
#endif
```

### 5.2 原子加载

```c
int32_t atomic_load_int32(const volatile atomic_int32_t* ptr) {
#ifdef _WIN32
    // Windows: 直接读取（保证原子性）
    return *ATOMIC_INT32(ptr);
#else
    // GCC/Clang: 使用__atomic_load
    return __atomic_load_n(ptr, __ATOMIC_SEQ_CST);
#endif
}

int32_t atomic_load_int32_explicit(const volatile atomic_int32_t* ptr,
                                        MemoryOrder_t order) {
#ifdef _WIN32
    compiler_barrier();
    int32_t value = *ATOMIC_INT32(ptr);
    compiler_barrier();
    return value;
#else
    int mem_order;
    switch (order) {
        case MEMORY_ORDER_RELAXED: mem_order = __ATOMIC_RELAXED; break;
        case MEMORY_ORDER_ACQUIRE: mem_order = __ATOMIC_ACQUIRE; break;
        case MEMORY_ORDER_ACQ_REL:  mem_order = __ATOMIC_ACQ_REL; break;
        case MEMORY_ORDER_SEQ_CST: mem_order = __ATOMIC_SEQ_CST; break;
        default: mem_order = __ATOMIC_SEQ_CST; break;
    }

    return __atomic_load_n(ptr, mem_order);
#endif
}
```

### 5.3 原子存储

```c
void atomic_store_int32(volatile atomic_int32_t* ptr, int32_t value) {
#ifdef _WIN32
    // Windows: 直接存储（保证原子性）
    *ATOMIC_INT32(ptr) = value;
#else
    // GCC/Clang: 使用__atomic_store
    __atomic_store_n(ptr, &value, __ATOMIC_SEQ_CST);
#endif
}

void atomic_store_int32_explicit(volatile atomic_int32_t* ptr,
                                      int32_t value,
                                      MemoryOrder_t order) {
#ifdef _WIN32
    compiler_barrier();
    *ATOMIC_INT32(ptr) = value;
    compiler_barrier();
#else
    int mem_order;
    switch (order) {
        case MEMORY_ORDER_RELAXED: mem_order = __ATOMIC_RELAXED; break;
        case MEMORY_ORDER_RELEASE: mem_order = __ATOMIC_RELEASE; break;
        case MEMORY_ORDER_ACQ_REL: mem_order = __ATOMIC_ACQ_REL; break;
        case MEMORY_ORDER_SEQ_CST: mem_order = __ATOMIC_SEQ_CST; break;
        default: mem_order = __ATOMIC_SEQ_CST; break;
    }

    __atomic_store_n(ptr, &value, mem_order);
#endif
}
```

### 5.4 原子比较并交换

```c
bool atomic_compare_exchange_int32(volatile atomic_int32_t* ptr,
                                       int32_t expected,
                                       int32_t desired) {
#ifdef _WIN32
    LONG old = InterlockedCompareExchange(ATOMIC_INT32(ptr), desired, expected);
    return (old == expected);
#else
    return __atomic_compare_exchange_n(ptr, &expected, desired,
                                        false, __ATOMIC_SEQ_CST,
                                        __ATOMIC_SEQ_CST);
#endif
}

AtomicCompareResult_t atomic_compare_exchange_strong_int32(
    volatile atomic_int32_t* ptr,
    int32_t expected,
    int32_t desired) {

    AtomicCompareResult_t result;

#ifdef _WIN32
    LONG old = InterlockedCompareExchange(ATOMIC_INT32(ptr), desired, expected);
    result.success = (old == expected);
    result.old_value = old;
#else
    result.success = __atomic_compare_exchange_n(ptr, &expected, desired,
                                                 false, __ATOMIC_SEQ_CST,
                                                 __ATOMIC_SEQ_CST);
    result.old_value = expected;
#endif

    return result;
}
```

### 5.5 原子加

```c
int32_t atomic_fetch_add_int32(volatile atomic_int32_t* ptr, int32_t value) {
#ifdef _WIN32
    return InterlockedExchangeAdd(ATOMIC_INT32(ptr), value);
#else
    return __atomic_fetch_add(ptr, value, __ATOMIC_SEQ_CST);
#endif
}

int32_t atomic_add_fetch_int32(volatile atomic_int32_t* ptr, int32_t value) {
#ifdef _WIN32
    return atomic_fetch_add_int32(ptr, value) + value;
#else
    return __atomic_add_fetch(ptr, value, __ATOMIC_SEQ_CST);
#endif
}
```

### 5.6 内存屏障

```c
void memory_barrier(void) {
#ifdef _WIN32
    MemoryBarrier();
#else
    __sync_synchronize();
#endif
}

void memory_barrier_acquire(void) {
#ifdef _WIN32
    _ReadWriteBarrier();
#else
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
#endif
}

void memory_barrier_release(void) {
#ifdef _WIN32
    _ReadWriteBarrier();
#else
    __atomic_thread_fence(__ATOMIC_RELEASE);
#endif
}

void memory_barrier_seq_cst(void) {
#ifdef _WIN32
    MemoryBarrier();
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}
```

## 6. 使用示例

### 6.1 原子计数器

```c
#include "atomic.h"

volatile atomic_int32_t counter = 0;

int main(void) {
    // 原子加
    int32_t old_value = atomic_fetch_add_int32(&counter, 1);
    printf("Old value: %d, New value: %d\n", old_value, old_value + 1);

    // 原子减
    old_value = atomic_fetch_sub_int32(&counter, 1);
    printf("Old value: %d, New value: %d\n", old_value, old_value - 1);

    // 原子加载
    int32_t value = atomic_load_int32(&counter);
    printf("Current value: %d\n", value);

    return 0;
}
```

### 6.2 CAS循环

```c
void cas_loop_example(volatile atomic_int32_t* ptr) {
    int32_t expected = atomic_load_int32(ptr);
    int32_t desired = expected + 1;

    while (1) {
        bool success = atomic_compare_exchange_int32(ptr, expected, desired);
        if (success) {
            printf("CAS succeeded: %d -> %d\n", expected, desired);
            break;
        }

        printf("CAS failed: expected %d, actual %d\n", expected, atomic_load_int32(ptr));

        // 重新加载当前值
        expected = atomic_load_int32(ptr);
        desired = expected + 1;
    }
}
```

### 6.3 无锁栈

```c
typedef struct Node {
    int data;
    struct Node* next;
} Node_t;

volatile atomic_ptr_t stack_top = NULL;

void push_stack(Node_t* node) {
    do {
        node->next = (Node_t*)atomic_load_ptr(&stack_top);
    } while (!atomic_compare_exchange_ptr(&stack_top, node->next, node));
}

Node_t* pop_stack(void) {
    Node_t* old_top;
    Node_t* new_top;

    do {
        old_top = (Node_t*)atomic_load_ptr(&stack_top);
        if (!old_top) {
            return NULL;  // 栈为空
        }
        new_top = old_top->next;
    } while (!atomic_compare_exchange_ptr(&stack_top, old_top, new_top));

    return old_top;
}

int main(void) {
    // 推入节点
    Node_t nodes[3];
    for (int i = 0; i < 3; i++) {
        nodes[i].data = i;
        push_stack(&nodes[i]);
    }

    // 弹出节点
    Node_t* node;
    while ((node = pop_stack()) != NULL) {
        printf("Popped: %d\n", node->data);
    }

    return 0;
}
```

### 6.4 内存序

```c
volatile atomic_int32_t data = 0;
volatile atomic_int32_t flag = 0;

void writer(void) {
    // 设置数据（释放语义）
    atomic_store_int32_explicit(&data, 42, MEMORY_ORDER_RELEASE);

    // 设置标志
    atomic_store_int32(&flag, 1);
}

void reader(void) {
    // 检查标志（获取语义）
    while (atomic_load_int32(&flag) == 0) {
        // 等待
    }

    // 加载数据（保证看到42）
    int32_t value = atomic_load_int32_explicit(&data, MEMORY_ORDER_ACQUIRE);
    printf("Data: %d\n", value);  // 保证输出42
}
```

## 7. 性能优化

### 7.1 优化策略

- 硬件指令：使用CPU原子指令
- 编译器优化：避免编译器重排
- 缓存优化：合理的内存序选择
- 无锁设计：减少锁竞争

### 7.2 性能考虑

- 原子操作开销：~10-100ns（CPU缓存命中）
- CAS操作开销：~10-100ns（无竞争）
- 竞争开销：随线程数增加
- 内存序影响：严格序开销更大

## 8. 线程安全

### 8.1 并发模型

- 原子操作：硬件保证的原子性
- CAS循环：无锁数据结构
- 内存序：保证正确的可见性

## 9. 测试策略

### 9.1 单元测试

```c
void test_atomic_basic(void) {
    volatile atomic_int32_t value = 0;

    // 测试加
    int32_t old = atomic_fetch_add_int32(&value, 10);
    assert(old == 0);
    assert(value == 10);

    // 测试减
    old = atomic_fetch_sub_int32(&value, 5);
    assert(old == 10);
    assert(value == 5);

    // 测试CAS
    bool success = atomic_compare_exchange_int32(&value, 5, 100);
    assert(success);
    assert(value == 100);
}
```

### 9.2 并发测试

```c
volatile atomic_int32_t counter = 0;

void increment_worker(void* arg) {
    for (int i = 0; i < 10000; i++) {
        atomic_fetch_add_int32(&counter, 1);
    }
}

void test_atomic_concurrent(void) {
    const int THREAD_COUNT = 10;
    Thread_t* threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        threads[i] = thread_create(increment_worker, NULL);
    }

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(threads[i]);
    }

    assert(counter == THREAD_COUNT * 10000);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 更多原子类型：float/double原子操作
- 原子数组：数组原子操作
- 原子结构：结构体原子操作
- 无锁队列：基于CAS的队列

### 10.2 性能优化

- RCU（Read-Copy-Update）：读优化
- 惰延迟优化：减少缓存一致性流量
- NUMA感知：NUMA架构优化
- 硬件特定优化：利用CPU特定指令
