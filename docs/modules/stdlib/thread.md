# Thread 模块设计文档

## 1. 模块概述

**模块名称**：Thread
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/thread.h`, `src/stdlib/src/thread.c`
**职责**：提供线程创建和管理，支持跨平台

### 1.1 设计目标

- 跨平台：支持Windows/Linux/macOS
- 简单易用：简洁的API设计
- 高性能：低开销的线程操作
- 可配置：支持线程属性配置
- 资源管理：自动资源清理

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 线程创建 | 创建新线程 |
| 线程等待 | 等待线程完成 |
| 线程分离 | 分离线程 |
| 线程ID | 获取线程ID |
| 线程属性 | 设置/获取线程属性 |
| 线程优先级 | 设置线程优先级 |

## 2. 数据结构设计

### 2.1 线程ID

```c
#ifdef _WIN32
    typedef DWORD ThreadId_t;
#else
    typedef pthread_t ThreadId_t;
#endif

// 空线程ID（主线程）
#define INVALID_THREAD_ID ((ThreadId_t)0)
```

### 2.2 线程函数

```c
typedef void* (*ThreadFunc)(void* arg);
```

### 2.3 线程

```c
typedef struct Thread {
    ThreadId_t id;          // 线程ID
    ThreadFunc func;         // 线程函数
    void* arg;              // 线程参数
    void* result;           // 线程返回值
    bool detached;          // 是否分离
    bool joined;            // 是否已等待
    void* user_data;        // 用户数据

#ifdef _WIN32
    HANDLE handle;          // Windows线程句柄
#else
    pthread_t pthread;      // POSIX线程
#endif
} Thread_t;
```

### 2.4 线程属性

```c
typedef struct ThreadAttr {
    size_t stack_size;      // 栈大小
    int priority;           // 优先级
    bool detached;          // 是否分离
    int cpu_affinity;       // CPU亲和性
} ThreadAttr_t;
```

## 3. 核心接口设计

### 3.1 线程创建

```c
// 创建线程
Thread_t* thread_create(ThreadFunc func, void* arg);

// 创建线程（指定属性）
Thread_t* thread_create_with_attr(ThreadFunc func, void* arg,
                                    const ThreadAttr_t* attr);
```

### 3.2 线程管理

```c
// 等待线程完成
int thread_join(Thread_t* thread);

// 分离线程
int thread_detach(Thread_t* thread);

// 取消线程（非强制）
int thread_cancel(Thread_t* thread);
```

### 3.3 线程ID操作

```c
// 获取当前线程ID
ThreadId_t get_current_thread_id(void);

// 比较线程ID
bool thread_equal(ThreadId_t t1, ThreadId_t t2);

// 线程ID是否有效
bool is_valid_thread_id(ThreadId_t id);
```

### 3.4 线程属性

```c
// 初始化线程属性
void thread_attr_init(ThreadAttr_t* attr);

// 设置栈大小
int thread_attr_set_stack_size(ThreadAttr_t* attr, size_t size);

// 获取栈大小
size_t thread_attr_get_stack_size(const ThreadAttr_t* attr);

// 设置优先级
int thread_attr_set_priority(ThreadAttr_t* attr, int priority);

// 设置CPU亲和性
int thread_attr_set_cpu_affinity(ThreadAttr_t* attr, int cpu);
```

### 3.5 线程操作

```c
// 退出当前线程
void thread_exit(void* result);

// 让出CPU
void thread_yield(void);

// 睡眠指定时间
void thread_sleep(uint32_t milliseconds);
```

### 3.6 线程局部存储

```c
// 创建线程局部存储键
int thread_key_create(int* key, void (*destructor)(void*));

// 删除线程局部存储键
int thread_key_delete(int key);

// 设置线程局部存储值
int thread_setspecific(int key, const void* value);

// 获取线程局部存储值
void* thread_getspecific(int key);
```

## 4. 架构设计

### 4.1 Thread模块架构

```
┌─────────────────────────────────────────┐
│             Thread Module              │
├─────────────────────────────────────────┤
│  Thread Management                      │
│  - create/join/detach                 │
│  - cancel                              │
├─────────────────────────────────────────┤
│  Thread ID                             │
│  - get_current_thread_id              │
│  - compare/equal                      │
├─────────────────────────────────────────┤
│  Thread Attributes                      │
│  - stack_size/priority/cpu_affinity  │
├─────────────────────────────────────────┤
│  Thread Operations                     │
│  - exit/yield/sleep                    │
├─────────────────────────────────────────┤
│  Thread Local Storage                   │
│  - key_create/delete                  │
│  - setspecific/getspecific             │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
Platform API  TLS Manager
（Windows/POSIX）
```

### 4.2 线程生命周期

```
Main Thread          Worker Thread
    │                       │
    │ create(func, arg)    │
    │ ────────────────>     │
    │   start worker        │
    │                       │
    │ ... do work ...      │ func(arg)
    │                       │   │
    │                       │   └─> execute
    │                       │       │
    │                       │   return result
    │                       │
    │ join()                │
    │ ────────────────>     │
    │   wait for finish      │
    │                       │
    │ └─<─────────────      │
    │   get result          │
    │                       │
    │   cleanup             │
```

## 5. 实现细节

### 5.1 创建线程

```c
#ifdef _WIN32
DWORD WINAPI thread_wrapper(LPVOID arg) {
    Thread_t* thread = (Thread_t*)arg;

    // 执行线程函数
    thread->result = thread->func(thread->arg);

    return 0;
}
#else
void* thread_wrapper(void* arg) {
    Thread_t* thread = (Thread_t*)arg;

    // 执行线程函数
    thread->result = thread->func(thread->arg);

    return NULL;
}
#endif

Thread_t* thread_create(ThreadFunc func, void* arg) {
    ThreadAttr_t attr;
    thread_attr_init(&attr);
    attr.stack_size = 0;      // 默认栈大小
    attr.priority = 0;         // 默认优先级
    attr.detached = false;     // 默认非分离
    attr.cpu_affinity = -1;   // 无CPU亲和性

    return thread_create_with_attr(func, arg, &attr);
}

Thread_t* thread_create_with_attr(ThreadFunc func, void* arg,
                                    const ThreadAttr_t* attr) {
    if (!func) return NULL;

    Thread_t* thread = malloc(sizeof(Thread_t));
    if (!thread) return NULL;

    memset(thread, 0, sizeof(Thread_t));

    thread->func = func;
    thread->arg = arg;
    thread->result = NULL;
    thread->detached = attr->detached;
    thread->joined = false;
    thread->user_data = NULL;

#ifdef _WIN32
    // 创建线程
    thread->handle = CreateThread(NULL, attr->stack_size,
                                   thread_wrapper, thread,
                                   attr->detached ? 0 : CREATE_SUSPENDED,
                                   &thread->id);
    if (!thread->handle) {
        free(thread);
        return NULL;
    }

    // 设置优先级
    if (attr->priority != 0) {
        SetThreadPriority(thread->handle,
                          attr->priority > 0 ? THREAD_PRIORITY_HIGHEST :
                                              THREAD_PRIORITY_LOWEST);
    }

    // 恢复线程
    if (!attr->detached) {
        ResumeThread(thread->handle);
    }
#else
    // 创建线程属性
    pthread_attr_t pthread_attr;
    pthread_attr_init(&pthread_attr);

    // 设置栈大小
    if (attr->stack_size > 0) {
        pthread_attr_setstacksize(&pthread_attr, attr->stack_size);
    }

    // 设置分离状态
    if (attr->detached) {
        pthread_attr_setdetachstate(&pthread_attr, PTHREAD_CREATE_DETACHED);
    }

    // 创建线程
    int result = pthread_create(&thread->pthread, &pthread_attr,
                                  thread_wrapper, thread);
    pthread_attr_destroy(&pthread_attr);

    if (result != 0) {
        free(thread);
        return NULL;
    }

    thread->id = (ThreadId_t)thread->pthread;

    // 设置CPU亲和性
    if (attr->cpu_affinity >= 0) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(attr->cpu_affinity, &cpuset);
        pthread_setaffinity_np(thread->pthread, sizeof(cpuset), &cpuset);
    }
#endif

    return thread;
}
```

### 5.2 等待线程

```c
int thread_join(Thread_t* thread) {
    if (!thread) return -1;

#ifdef _WIN32
    // 等待线程完成
    DWORD result = WaitForSingleObject(thread->handle, INFINITE);
    if (result != WAIT_OBJECT_0) {
        return -1;
    }

    // 获取线程返回值
    DWORD exit_code;
    if (!GetExitCodeThread(thread->handle, &exit_code)) {
        return -1;
    }

    thread->joined = true;

    // 关闭线程句柄
    CloseHandle(thread->handle);
    thread->handle = NULL;
#else
    // 等待线程完成
    int result = pthread_join(thread->pthread, &thread->result);
    if (result != 0) {
        return -1;
    }

    thread->joined = true;
#endif

    return 0;
}
```

### 5.3 分离线程

```c
int thread_detach(Thread_t* thread) {
    if (!thread || thread->detached) return -1;

#ifdef _WIN32
    // Windows没有分离概念，直接关闭句柄
    if (thread->handle) {
        CloseHandle(thread->handle);
        thread->handle = NULL;
    }
#else
    // 分离线程
    int result = pthread_detach(thread->pthread);
    if (result != 0) {
        return -1;
    }
#endif

    thread->detached = true;

    return 0;
}
```

### 5.4 获取当前线程ID

```c
ThreadId_t get_current_thread_id(void) {
#ifdef _WIN32
    return GetCurrentThreadId();
#else
    return (ThreadId_t)pthread_self();
#endif
}
```

### 5.5 睡眠

```c
void thread_sleep(uint32_t milliseconds) {
#ifdef _WIN32
    Sleep(milliseconds);
#else
    usleep(milliseconds * 1000);
#endif
}
```

### 5.6 线程局部存储

```c
#ifdef _WIN32
    static DWORD tls_keys[256];
    static int tls_key_count = 0;
#else
    static pthread_key_t tls_keys[256];
    static int tls_key_count = 0;
#endif

int thread_key_create(int* key, void (*destructor)(void*)) {
    if (!key) return -1;

    if (tls_key_count >= 256) {
        return -1;  // 键已用完
    }

#ifdef _WIN32
    DWORD tls_key = TlsAlloc();
    if (tls_key == TLS_OUT_OF_INDEXES) {
        return -1;
    }

    *key = (int)tls_key;
    tls_keys[tls_key_count++] = tls_key;
#else
    pthread_key_t tls_key;
    int result = pthread_key_create(&tls_key, destructor);
    if (result != 0) {
        return -1;
    }

    *key = (int)tls_key;
    tls_keys[tls_key_count++] = tls_key;
#endif

    return 0;
}

int thread_setspecific(int key, const void* value) {
    if (key < 0 || key >= tls_key_count) return -1;

#ifdef _WIN32
    if (!TlsSetValue(tls_keys[key], (LPVOID)value)) {
        return -1;
    }
#else
    if (pthread_setspecific(tls_keys[key], value) != 0) {
        return -1;
    }
#endif

    return 0;
}

void* thread_getspecific(int key) {
    if (key < 0 || key >= tls_key_count) return NULL;

#ifdef _WIN32
    return TlsGetValue(tls_keys[key]);
#else
    return pthread_getspecific(tls_keys[key]);
#endif
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "thread.h"

void worker(void* arg) {
    printf("Worker thread: %lu\n", get_current_thread_id());

    int* data = (int*)arg;
    printf("Data: %d\n", *data);

    // 返回结果
    int* result = malloc(sizeof(int));
    *result = *data * 2;

    thread_exit(result);
}

int main(void) {
    int data = 42;

    // 创建线程
    Thread_t* thread = thread_create(worker, &data);
    if (!thread) {
        printf("Failed to create thread\n");
        return -1;
    }

    printf("Main thread: %lu\n", get_current_thread_id());

    // 等待线程完成
    int result = thread_join(thread);
    if (result != 0) {
        printf("Failed to join thread\n");
    }

    // 获取线程返回值
    int* thread_result = (int*)thread->result;
    if (thread_result) {
        printf("Thread result: %d\n", *thread_result);
        free(thread_result);
    }

    free(thread);

    return 0;
}
```

### 6.2 多线程并行

```c
void parallel_worker(void* arg) {
    int* array = (int*)arg;
    int start = ((int*)arg)[0];
    int end = ((int*)arg)[1];

    for (int i = start; i < end; i++) {
        array[i] *= 2;
    }
}

int main(void) {
    const int ARRAY_SIZE = 1000;
    int array[ARRAY_SIZE];

    // 初始化数组
    for (int i = 0; i < ARRAY_SIZE; i++) {
        array[i] = i;
    }

    // 创建多个线程
    const int THREAD_COUNT = 4;
    Thread_t* threads[THREAD_COUNT];
    int work_ranges[THREAD_COUNT][2];

    int chunk_size = ARRAY_SIZE / THREAD_COUNT;
    for (int i = 0; i < THREAD_COUNT; i++) {
        work_ranges[i][0] = i * chunk_size;
        work_ranges[i][1] = (i == THREAD_COUNT - 1) ? ARRAY_SIZE : (i + 1) * chunk_size;

        threads[i] = thread_create(parallel_worker, work_ranges[i]);
    }

    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(threads[i]);
    }

    // 验证结果
    for (int i = 0; i < ARRAY_SIZE; i++) {
        assert(array[i] == i * 2);
    }

    printf("Parallel processing completed\n");

    return 0;
}
```

### 6.3 线程局部存储

```c
void tls_worker(void* arg) {
    // 设置线程局部存储
    int* thread_data = malloc(sizeof(int));
    *thread_data = get_current_thread_id();

    int key = *(int*)arg;
    thread_setspecific(key, thread_data);

    // 获取线程局部存储
    int* data = (int*)thread_getspecific(key);
    printf("Thread %lu: data = %d\n", get_current_thread_id(), *data);

    free(thread_data);
}

int main(void) {
    int key;
    thread_key_create(&key, NULL);

    const int THREAD_COUNT = 4;
    Thread_t* threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        threads[i] = thread_create(tls_worker, &key);
    }

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(threads[i]);
    }

    thread_key_delete(key);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 平台优化：使用平台原生API
- 栈大小调整：根据需求调整栈大小
- CPU亲和性：减少缓存失效
- 线程池：复用线程

### 7.2 性能考虑

- 线程创建开销：~1-10ms（平台相关）
- 线程切换开销：~1-10μs
- 上下文大小：~1-10MB（栈大小）

## 8. 线程安全

### 8.1 并发模型

- 共享资源：通过Mutex保护
- 线程局部存储：每个线程独立存储
- 原子操作：通过Atomic模块

## 9. 测试策略

### 9.1 单元测试

```c
void test_thread_basic(void) {
    bool executed = false;
    void simple_worker(void* arg) {
        executed = true;
    }

    Thread_t* thread = thread_create(simple_worker, NULL);
    assert(thread != NULL);

    thread_join(thread);

    assert(executed);
    free(thread);
}
```

### 9.2 并发测试

```c
void test_thread_concurrent(void) {
    static int counter = 0;
    Mutex_t* mutex = mutex_create();

    void increment_worker(void* arg) {
        for (int i = 0; i < 10000; i++) {
            mutex_lock(mutex);
            counter++;
            mutex_unlock(mutex);
        }
    }

    const int THREAD_COUNT = 10;
    Thread_t* threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        threads[i] = thread_create(increment_worker, mutex);
    }

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(threads[i]);
    }

    assert(counter == THREAD_COUNT * 10000);

    mutex_destroy(mutex);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 线程池：线程池复用
- 读写锁：Read-Write Lock
- 自旋锁：Spin Lock
- 条件变量：Condition Variable

### 10.2 性能优化

- 协程：轻量级线程
- 工作窃取：Work Stealing
- NUMA感知：NUMA架构优化
- 线程本地缓存：减少竞争
