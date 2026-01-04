# Mutex 模块设计文档

## 1. 模块概述

**模块名称**：Mutex
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/mutex.h`, `src/stdlib/src/mutex.c`
**职责**：提供互斥锁，保护共享资源的并发访问

### 1.1 设计目标

- 线程安全：保护共享资源
- 跨平台：支持Windows/Linux/macOS
- 高性能：低开销的锁操作
- 可重入：支持可重入锁
- 超时：支持带超时的锁操作

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 锁创建 | 创建互斥锁 |
| 加锁/解锁 | 获取和释放锁 |
| 尝试加锁 | 非阻塞式加锁 |
| 超时加锁 | 带超时的加锁 |
| 锁销毁 | 销毁互斥锁 |

## 2. 数据结构设计

### 2.1 互斥锁

```c
typedef struct Mutex {
    // 平台特定实现
#ifdef _WIN32
    CRITICAL_SECTION cs;       // Windows CRITICAL_SECTION
#else
    pthread_mutex_t mutex;    // POSIX pthread_mutex_t
#endif

    // 可重入锁信息
    ThreadId owner;          // 锁拥有者
    int lock_count;           // 锁计数（可重入）
} Mutex_t;
```

### 2.2 超时配置

```c
typedef struct MutexConfig {
    bool recursive;            // 是否可重入
    bool timeout_enabled;      // 是否启用超时
    uint32_t timeout_ms;      // 超时时间（毫秒）
} MutexConfig_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建互斥锁
Mutex_t* mutex_create(void);

// 创建互斥锁（指定配置）
Mutex_t* mutex_create_with_config(const MutexConfig_t* config);

// 销毁互斥锁
void mutex_destroy(Mutex_t* mutex);
```

### 3.2 加锁/解锁

```c
// 加锁（阻塞）
void mutex_lock(Mutex_t* mutex);

// 解锁
void mutex_unlock(Mutex_t* mutex);

// 尝试加锁（非阻塞）
int mutex_trylock(Mutex_t* mutex);

// 加锁（带超时）
int mutex_lock_timeout(Mutex_t* mutex, uint32_t timeout_ms);
```

### 3.3 锁状态查询

```c
// 检查锁是否被持有
bool mutex_is_locked(const Mutex_t* mutex);

// 获取锁拥有者
ThreadId mutex_get_owner(const Mutex_t* mutex);

// 获取锁计数
int mutex_get_lock_count(const Mutex_t* mutex);
```

## 4. 架构设计

### 4.1 Mutex架构

```
┌─────────────────────────────────────────┐
│              Mutex Module               │
├─────────────────────────────────────────┤
│  Mutex Management                       │
│  - create/destroy                       │
│  - lock/unlock                          │
│  - trylock/lock_timeout                │
├─────────────────────────────────────────┤
│  State Query                            │
│  - is_locked                           │
│  - get_owner                           │
│  - get_lock_count                      │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
Platform API  Recursive Logic
（Windows/POSIX）
```

### 4.2 加锁流程

```
Thread 1                Thread 2
    │                       │
    │ lock()               │
    │ ──────────────>       │
    │   check free?         │
    │   └─> Yes ──> acquire │
    │                       │
    │   mark owner          │
    │   owner = Thread 1    │
    │                       │
    │   return               │
    │ <──────────────        │
    │                       │
    │ ... do work ...        │
    │                       │
    │ unlock()              │ lock()
    │                       │ ──────────────>
    │   mark free           │ check owner
    │   owner = 0           │ └─> Not free (Thread 1)
    │                       │
    │   return               │ └─> block (wait)
    │                       │
    │                       │
    │                       │ unlock()
    │                       │ ──────────────>
    │                       │ mark free
    │                       │ owner = 0
    │                       │ return
    │                       │ <──────────────
    │                       │
    │                       │ retry lock()
    │                       │ └─> acquire
    │                       │ return
```

## 5. 实现细节

### 5.1 创建互斥锁

```c
Mutex_t* mutex_create(void) {
    MutexConfig_t config;
    config.recursive = false;
    config.timeout_enabled = false;
    config.timeout_ms = 0;

    return mutex_create_with_config(&config);
}

Mutex_t* mutex_create_with_config(const MutexConfig_t* config) {
    Mutex_t* mutex = malloc(sizeof(Mutex_t));
    if (!mutex) return NULL;

    memset(mutex, 0, sizeof(Mutex_t));

#ifdef _WIN32
    InitializeCriticalSection(&mutex->cs);
#else
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);

    // 可重入锁
    if (config->recursive) {
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    } else {
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_DEFAULT);
    }

    pthread_mutex_init(&mutex->mutex, &attr);
    pthread_mutexattr_destroy(&attr);
#endif

    mutex->owner = 0;
    mutex->lock_count = 0;

    return mutex;
}
```

### 5.2 加锁

```c
void mutex_lock(Mutex_t* mutex) {
    if (!mutex) return;

#ifdef _WIN32
    EnterCriticalSection(&mutex->cs);
#else
    pthread_mutex_lock(&mutex->mutex);
#endif

    // 记录锁拥有者（可重入支持）
    ThreadId current_thread = get_current_thread_id();

    if (mutex->owner == current_thread) {
        mutex->lock_count++;
    } else {
        mutex->owner = current_thread;
        mutex->lock_count = 1;
    }
}
```

### 5.3 解锁

```c
void mutex_unlock(Mutex_t* mutex) {
    if (!mutex) return;

    ThreadId current_thread = get_current_thread_id();

    // 检查锁拥有者
    if (mutex->owner != current_thread) {
        // 不是锁拥有者，可能错误
        return;
    }

    // 减少锁计数
    mutex->lock_count--;

    // 只有计数为0才真正释放锁
    if (mutex->lock_count == 0) {
        mutex->owner = 0;

#ifdef _WIN32
        LeaveCriticalSection(&mutex->cs);
#else
        pthread_mutex_unlock(&mutex->mutex);
#endif
    }
}
```

### 5.4 尝试加锁

```c
int mutex_trylock(Mutex_t* mutex) {
    if (!mutex) return -1;

#ifdef _WIN32
    BOOL result = TryEnterCriticalSection(&mutex->cs);
    if (!result) {
        return -1;  // 锁已被持有
    }
#else
    int result = pthread_mutex_trylock(&mutex->mutex);
    if (result != 0) {
        return -1;  // 锁已被持有
    }
#endif

    // 记录锁拥有者
    ThreadId current_thread = get_current_thread_id();

    if (mutex->owner == current_thread) {
        mutex->lock_count++;
    } else {
        mutex->owner = current_thread;
        mutex->lock_count = 1;
    }

    return 0;
}
```

### 5.5 超时加锁

```c
int mutex_lock_timeout(Mutex_t* mutex, uint32_t timeout_ms) {
    if (!mutex) return -1;

#ifdef _WIN32
    // Windows不支持超时锁，使用trylock循环
    uint64_t start_time = platform_get_current_time_ms();
    uint64_t elapsed = 0;

    while (elapsed < timeout_ms) {
        int result = mutex_trylock(mutex);
        if (result == 0) {
            return 0;  // 成功
        }

        // 等待一小段时间
        platform_sleep(10);  // 10ms
        elapsed = platform_get_current_time_ms() - start_time;
    }

    return -1;  // 超时
#else
    // Linux/macOS使用pthread_mutex_timedlock
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_ms / 1000;
    ts.tv_nsec += (timeout_ms % 1000) * 1000000;
    if (ts.tv_nsec >= 1000000000) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000;
    }

    int result = pthread_mutex_timedlock(&mutex->mutex, &ts);
    if (result != 0) {
        return -1;  // 超时
    }

    // 记录锁拥有者
    ThreadId current_thread = get_current_thread_id();

    if (mutex->owner == current_thread) {
        mutex->lock_count++;
    } else {
        mutex->owner = current_thread;
        mutex->lock_count = 1;
    }

    return 0;
#endif
}
```

### 5.6 销毁互斥锁

```c
void mutex_destroy(Mutex_t* mutex) {
    if (!mutex) return;

#ifdef _WIN32
    DeleteCriticalSection(&mutex->cs);
#else
    pthread_mutex_destroy(&mutex->mutex);
#endif

    free(mutex);
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "mutex.h"

int main(void) {
    // 创建互斥锁
    Mutex_t* mutex = mutex_create();

    // 加锁
    mutex_lock(mutex);

    // 访问共享资源
    static int counter = 0;
    counter++;

    // 解锁
    mutex_unlock(mutex);

    // 销毁互斥锁
    mutex_destroy(mutex);

    return 0;
}
```

### 6.2 可重入锁

```c
void recursive_function(Mutex_t* mutex, int depth) {
    mutex_lock(mutex);

    printf("Depth: %d\n", depth);

    if (depth > 0) {
        // 递归调用（同一个线程可以重复加锁）
        recursive_function(mutex, depth - 1);
    }

    mutex_unlock(mutex);
}

int main(void) {
    // 创建可重入锁
    MutexConfig_t config;
    config.recursive = true;
    config.timeout_enabled = false;
    config.timeout_ms = 0;

    Mutex_t* mutex = mutex_create_with_config(&config);

    // 递归调用
    recursive_function(mutex, 3);

    mutex_destroy(mutex);

    return 0;
}
```

### 6.3 超时加锁

```c
int main(void) {
    Mutex_t* mutex = mutex_create();

    // 在另一个线程中持锁（模拟）
    Thread_t thread;
    thread_create(&thread, hold_mutex_thread, mutex);

    // 等待一段时间
    platform_sleep(100);

    // 尝试加锁（带超时）
    int result = mutex_lock_timeout(mutex, 200);  // 200ms超时
    if (result == 0) {
        printf("Lock acquired\n");
        mutex_unlock(mutex);
    } else {
        printf("Lock timeout\n");
    }

    thread_join(&thread);
    mutex_destroy(mutex);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 平台优化：使用平台原生API
- 可重入锁：避免不必要的递归锁
- 超时检查：快速超时返回
- 缓存友好：最小化锁数据结构

### 7.2 性能考虑

- 加锁开销：<100ns（无竞争）
- 解锁开销：<50ns
- 竞争开销：取决于等待线程数

## 8. 线程安全

### 8.1 并发模型

- 互斥访问：同一时间只有一个线程持有锁
- 可重入支持：同一线程可以多次加锁
- 超时保护：避免无限等待

## 9. 测试策略

### 9.1 单元测试

```c
void test_mutex_basic(void) {
    Mutex_t* mutex = mutex_create();

    // 测试加锁/解锁
    mutex_lock(mutex);
    assert(mutex_is_locked(mutex));
    assert(mutex_get_lock_count(mutex) == 1);

    mutex_unlock(mutex);
    assert(!mutex_is_locked(mutex));

    mutex_destroy(mutex);
}
```

### 9.2 并发测试

```c
void test_mutex_concurrent(void) {
    Mutex_t* mutex = mutex_create();
    static int counter = 0;

    const int THREAD_COUNT = 10;
    const int ITERATIONS = 10000;
    Thread_t threads[THREAD_COUNT];

    // 创建多个线程
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_create(&threads[i], worker_increment, mutex);
    }

    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(&threads[i]);
    }

    // 验证计数器
    assert(counter == THREAD_COUNT * ITERATIONS);

    mutex_destroy(mutex);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 读写锁：Read-Write Lock
- 自旋锁：Spin Lock
- 原子锁：基于CAS的锁

### 10.2 性能优化

- 无锁实现：基于CAS的无锁互斥
- 锁分段：减少锁竞争
- 公平锁：FIFO调度
