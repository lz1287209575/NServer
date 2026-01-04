# ThreadPool 模块设计文档

## 1. 模块概述

**模块名称**：ThreadPool  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/thread_pool.h`, `src/stdlib/src/thread_pool.c`  
**职责**：提供高效的线程池，支持任务调度和负载均衡

### 1.1 设计目标

- 任务复用：线程复用，减少创建销毁开销
- 动态扩容：根据负载动态调整线程数
- 任务优先级：支持优先级队列
- 工作窃取：支持WorkStealing模式（可选）
- 异常处理：任务异常捕获和恢复

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 任务提交 | 同步/异步提交任务 |
| 优先级队列 | 支持高/中/低优先级 |
| 线程管理 | 动态创建/销毁线程 |
| 负载均衡 | 任务分配策略 |
| 结果获取 | Future/Promise模式 |
| 线程池关闭 | 优雅关闭 |

## 2. 数据结构设计

### 2.1 任务结构

```c
typedef struct Task {
    void (*function)(void* arg);  // 任务函数
    void* arg;                  // 任务参数
    void* result;               // 任务结果（异步）
    int priority;               // 优先级
    uint64_t id;               // 任务ID
    bool completed;             // 是否完成
    Condition_t* done;         // 完成条件变量
} Task_t;
```

### 2.2 Future结构

```c
typedef struct Future {
    Task_t* task;              // 关联的任务
    void* result;              // 结果
    int error;                 // 错误码
    bool ready;                // 是否就绪
    Mutex_t mutex;             // 互斥锁
    Condition_t cond;          // 条件变量
} Future_t;
```

### 2.3 线程池结构

```c
typedef struct ThreadPool {
    Thread_t* threads;         // 线程数组
    uint32_t thread_count;     // 线程数量
    uint32_t min_threads;      // 最小线程数
    uint32_t max_threads;      // 最大线程数
    
    PriorityQueue_t* task_queue;  // 任务队列
    Mutex_t queue_mutex;       // 队列锁
    Condition_t queue_not_empty; // 队列非空条件
    
    volatile bool running;     // 运行状态
    uint64_t next_task_id;     // 下一个任务ID
    
    // 统计信息
    uint64_t total_tasks;       // 总任务数
    uint64_t completed_tasks;  // 完成任务数
    uint64_t rejected_tasks;   // 拒绝任务数
} ThreadPool_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建线程池（使用默认配置）
ThreadPool_t* thread_pool_create(void);

// 创建线程池（指定线程数）
ThreadPool_t* thread_pool_create_with_threads(uint32_t min_threads,
                                             uint32_t max_threads);

// 销毁线程池（等待所有任务完成）
void thread_pool_destroy(ThreadPool_t* pool);
```

### 3.2 任务提交

```c
// 提交任务（异步）
Future_t* thread_pool_submit(ThreadPool_t* pool,
                               void (*function)(void* arg),
                               void* arg);

// 提交任务（带优先级）
Future_t* thread_pool_submit_with_priority(ThreadPool_t* pool,
                                           void (*function)(void* arg),
                                           void* arg,
                                           int priority);

// 提交任务（同步，等待结果）
void* thread_pool_execute(ThreadPool_t* pool,
                         void (*function)(void* arg),
                         void* arg);

// 批量提交任务
void thread_pool_submit_batch(ThreadPool_t* pool,
                              void (*functions[])(void*),
                              void** args,
                              uint32_t count,
                              Future_t** futures);
```

### 3.3 Future操作

```c
// 等待任务完成（阻塞）
void* future_wait(Future_t* future);

// 等待任务完成（带超时）
void* future_wait_timeout(Future_t* future, uint32_t timeout_ms);

// 检查任务是否完成
bool future_is_ready(Future_t* future);

// 获取结果（不等待）
void* future_get(Future_t* future);

// 销毁Future
void future_destroy(Future_t* future);
```

### 3.4 线程池控制

```c
// 获取当前线程数
uint32_t thread_pool_get_thread_count(ThreadPool_t* pool);

// 设置最小/最大线程数
int thread_pool_set_thread_limits(ThreadPool_t* pool,
                                  uint32_t min_threads,
                                  uint32_t max_threads);

// 暂停线程池（不接收新任务）
void thread_pool_pause(ThreadPool_t* pool);

// 恢复线程池
void thread_pool_resume(ThreadPool_t* pool);

// 优雅关闭（等待任务完成）
void thread_pool_shutdown(ThreadPool_t* pool);

// 强制关闭（不等待任务完成）
void thread_pool_shutdown_now(ThreadPool_t* pool);
```

### 3.5 统计信息

```c
typedef struct ThreadPoolStats {
    uint32_t thread_count;     // 当前线程数
    uint64_t total_tasks;       // 总任务数
    uint64_t completed_tasks;  // 完成任务数
    uint64_t pending_tasks;    // 待处理任务数
    uint64_t rejected_tasks;   // 拒绝任务数
} ThreadPoolStats_t;

ThreadPoolStats_t thread_pool_get_stats(ThreadPool_t* pool);
```

## 4. 架构设计

### 4.1 ThreadPool模块架构

```
┌─────────────────────────────────────────────────┐
│              ThreadPool Module                │
├─────────────────────────────────────────────────┤
│  API Layer                                     │
│  - thread_pool_submit()                       │
│  - thread_pool_execute()                      │
│  - future_wait()                              │
├─────────────────────────────────────────────────┤
│  Task Queue (PriorityQueue)                    │
│  - High / Medium / Low                        │
├─────────────────────────────────────────────────┤
│  Worker Threads                                │
│  - Thread 1, Thread 2, ..., Thread N         │
├─────────────────────────────────────────────────┤
│  Future Management                            │
│  - Result storage                             │
│  - Synchronization                           │
└─────────────────────────────────────────────────┘
```

### 4.2 任务提交流程

```
Application
     │
     │ thread_pool_submit()
     │
     ↓
ThreadPool
     │
     │ ──> Create Task
     │
     │ ──> Push to Queue
     │         (PriorityQueue)
     │
     │ ──> Signal Queue Not Empty
     │
     ↓
Worker Thread (Idle)
     │
     │ Wait for Task
     │
     │ ──> Pop from Queue
     │
     │ ──> Execute Function
     │
     │ ──> Set Result
     │
     │ ──> Signal Future Ready
```

### 4.3 Future/Promise模式

```
Application Thread            Worker Thread
       │                            │
       │ submit(task)              │
       │ ──────────────────────>   │
       │                            │
       │ return future              │
       │ <──────────────────────   │
       │                            │
       │ do other work              │
       │                            │ execute task
       │                            │
       │ wait(future)               │
       │ ──────────────────────>   │
       │   wait for result          │
       │                            │
       │                            │ task complete
       │                            │
       │ result                     │
       │ <──────────────────────   │
```

## 5. 实现细节

### 5.1 线程创建

```c
static void* worker_thread(void* arg) {
    ThreadPool_t* pool = (ThreadPool_t*)arg;
    
    while (pool->running) {
        // 等待任务
        mutex_lock(&pool->queue_mutex);
        
        while (priority_queue_is_empty(pool->task_queue) && pool->running) {
            condition_wait(&pool->queue_not_empty, &pool->queue_mutex);
        }
        
        if (!pool->running) {
            mutex_unlock(&pool->queue_mutex);
            break;
        }
        
        // 取出高优先级任务
        Task_t* task = (Task_t*)priority_queue_pop(pool->task_queue);
        
        mutex_unlock(&pool->queue_mutex);
        
        // 执行任务
        if (task) {
            task->function(task->arg);
            
            // 标记任务完成
            mutex_lock(&task->done->mutex);
            task->completed = true;
            condition_broadcast(&task->done);
            mutex_unlock(&task->done->mutex);
        }
    }
    
    return NULL;
}
```

### 5.2 任务提交

```c
Future_t* thread_pool_submit(ThreadPool_t* pool,
                               void (*function)(void* arg),
                               void* arg) {
    // 创建任务
    Task_t* task = malloc(sizeof(Task_t));
    task->function = function;
    task->arg = arg;
    task->priority = 0;  // 默认优先级
    task->id = atomic_fetch_and_add(&pool->next_task_id, 1);
    task->completed = false;
    task->done = condition_create();
    
    // 创建Future
    Future_t* future = malloc(sizeof(Future_t));
    future->task = task;
    future->result = NULL;
    future->error = 0;
    future->ready = false;
    mutex_init(&future->mutex);
    condition_init(&future->cond);
    
    // 提交到队列
    mutex_lock(&pool->queue_mutex);
    
    if (priority_queue_push(pool->task_queue, task) != 0) {
        // 队列满，拒绝任务
        mutex_unlock(&pool->queue_mutex);
        pool->rejected_tasks++;
        free(task);
        free(future);
        return NULL;
    }
    
    pool->total_tasks++;
    condition_signal(&pool->queue_not_empty);
    mutex_unlock(&pool->queue_mutex);
    
    return future;
}
```

### 5.3 结果等待

```c
void* future_wait(Future_t* future) {
    mutex_lock(&future->cond.mutex);
    
    while (!future->ready) {
        condition_wait(&future->cond, &future->cond.mutex);
    }
    
    mutex_unlock(&future->cond.mutex);
    
    return future->result;
}

void* future_wait_timeout(Future_t* future, uint32_t timeout_ms) {
    mutex_lock(&future->cond.mutex);
    
    uint64_t start = platform_get_current_time_ms();
    
    while (!future->ready) {
        uint64_t elapsed = platform_get_current_time_ms() - start;
        if (elapsed >= timeout_ms) {
            mutex_unlock(&future->cond.mutex);
            return NULL;  // 超时
        }
        
        condition_wait_timeout(&future->cond,
                                &future->cond.mutex,
                                timeout_ms - elapsed);
    }
    
    mutex_unlock(&future->cond.mutex);
    
    return future->result;
}
```

### 5.4 动态扩容

```c
int thread_pool_expand(ThreadPool_t* pool) {
    if (pool->thread_count >= pool->max_threads) {
        return -1;  // 已达最大线程数
    }
    
    // 创建新线程
    Thread_t new_thread = thread_create(worker_thread, pool);
    if (!new_thread) {
        return -1;
    }
    
    // 添加到线程数组
    uint32_t new_count = pool->thread_count + 1;
    Thread_t* new_threads = realloc(pool->threads,
                                      sizeof(Thread_t) * new_count);
    if (!new_threads) {
        return -1;
    }
    
    new_threads[pool->thread_count] = new_thread;
    pool->threads = new_threads;
    pool->thread_count = new_count;
    
    return 0;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "thread_pool.h"

void task_function(void* arg) {
    int value = *(int*)arg;
    printf("Task executed: %d\n", value);
    free(arg);
}

int main(void) {
    // 创建线程池（4-8个线程）
    ThreadPool_t* pool = thread_pool_create_with_threads(4, 8);
    
    // 提交任务
    for (int i = 0; i < 10; ++i) {
        int* arg = malloc(sizeof(int));
        *arg = i;
        
        Future_t* future = thread_pool_submit(pool, task_function, arg);
        
        // 可以选择等待或不等待
        if (i == 9) {
            future_wait(future);  // 等待最后一个任务
            future_destroy(future);
        }
    }
    
    // 等待所有任务完成
    thread_pool_shutdown(pool);
    
    // 销毁线程池
    thread_pool_destroy(pool);
    
    return 0;
}
```

### 6.2 同步执行

```c
void sync_task(void* arg) {
    return (void*)(uint64_t)(*(int*)arg * 2);
}

int main(void) {
    ThreadPool_t* pool = thread_pool_create();
    
    int input = 21;
    int result = (int)(uint64_t)thread_pool_execute(pool, sync_task, &input);
    
    printf("Result: %d\n", result);  // 42
    
    thread_pool_destroy(pool);
    return 0;
}
```

### 6.3 优先级任务

```c
void high_priority_task(void* arg) {
    printf("High priority task\n");
}

void low_priority_task(void* arg) {
    printf("Low priority task\n");
}

int main(void) {
    ThreadPool_t* pool = thread_pool_create();
    
    // 先提交低优先级任务
    thread_pool_submit_with_priority(pool, low_priority_task,
                                     NULL, 10);
    
    // 再提交高优先级任务
    thread_pool_submit_with_priority(pool, high_priority_task,
                                     NULL, 1);
    
    // 等待任务完成
    thread_pool_shutdown(pool);
    thread_pool_destroy(pool);
    
    return 0;
}
```

### 6.4 批量提交

```c
void task(void* arg) {
    int id = *(int*)arg;
    printf("Task %d\n", id);
    free(arg);
}

int main(void) {
    ThreadPool_t* pool = thread_pool_create();
    
    const int TASK_COUNT = 100;
    void (*functions[TASK_COUNT])(void*) = {task};
    void* args[TASK_COUNT];
    Future_t* futures[TASK_COUNT];
    
    // 准备任务参数
    for (int i = 0; i < TASK_COUNT; ++i) {
        args[i] = malloc(sizeof(int));
        *(int*)args[i] = i;
    }
    
    // 批量提交
    thread_pool_submit_batch(pool, functions, args, TASK_COUNT, futures);
    
    // 等待所有任务完成
    for (int i = 0; i < TASK_COUNT; ++i) {
        future_wait(futures[i]);
        future_destroy(futures[i]);
    }
    
    thread_pool_destroy(pool);
    return 0;
}
```

### 6.5 性能监控

```c
void monitor_thread_pool(ThreadPool_t* pool) {
    while (1) {
        sleep(5);  // 每5秒
        
        ThreadPoolStats_t stats = thread_pool_get_stats(pool);
        
        printf("ThreadPool Stats:\n");
        printf("  Threads: %u/%u\n",
               stats.thread_count,
               pool->max_threads);
        printf("  Total: %lu\n", stats.total_tasks);
        printf("  Completed: %lu\n", stats.completed_tasks);
        printf("  Pending: %lu\n", stats.pending_tasks);
        printf("  Rejected: %lu\n", stats.rejected_tasks);
    }
}
```

## 7. 性能优化

### 7.1 任务队列

- 优先级队列：使用堆实现
- 批量出队：一次取出多个任务
- 无锁队列：可选的LockFreeQueue

### 7.2 线程管理

- 动态扩容：根据负载调整线程数
- 线程复用：避免频繁创建/销毁
- CPU亲和性：绑定到特定CPU核心

### 7.3 内存优化

- 任务池：复用Task对象
- Future池：复用Future对象
- 内存对齐：优化缓存命中率

## 8. 线程安全

### 8.1 并发模型

```
┌─────────────┐  ┌─────────────┐  ┌─────────────┐
│ Application │  │ Application │  │ Application │
│   Thread 1   │  │   Thread 2   │  │   Thread 3   │
└──────┬──────┘  └──────┬──────┘  └──────┬──────┘
       │                  │                  │
       │ submit()         │ submit()         │ submit()
       │                  │                  │
       └──────────┬───────┴──────────┬───────┘
                  │                   │
                  ↓                   ↓
           ┌──────────────────────────────┐
           │     ThreadPool             │
           │  ┌─────────────────────┐  │
           │  │  Task Queue         │  │
           │  │  (PriorityQueue)    │  │
           │  └──────────┬──────────┘  │
           │             │              │
           │    ┌────────┴──────┐      │
           │    │ Workers 1-N   │      │
           │    └───────┬──────┘      │
           └────────────────┼───────────┘
                          │
                     execute tasks
```

### 8.2 锁策略

- 队列锁：保护任务队列
- Future锁：保护结果访问
- 细粒度锁：减少锁竞争
- 无锁队列：可选实现

## 9. 测试策略

### 9.1 单元测试

```c
void test_thread_pool_basic(void) {
    ThreadPool_t* pool = thread_pool_create();
    
    int completed = 0;
    void task(void* arg) {
        *(int*)arg = 1;
    }
    
    Future_t* future = thread_pool_submit(pool, task, &completed);
    future_wait(future);
    
    assert(completed == 1);
    
    future_destroy(future);
    thread_pool_destroy(pool);
}
```

### 9.2 性能测试

```c
void test_thread_pool_throughput(void) {
    ThreadPool_t* pool = thread_pool_create_with_threads(4, 8);
    
    uint64_t start = platform_get_current_time_us();
    
    // 提交100万个任务
    for (int i = 0; i < 1000000; ++i) {
        thread_pool_submit(pool, dummy_task, NULL);
    }
    
    // 等待所有任务完成
    thread_pool_shutdown(pool);
    
    uint64_t elapsed = platform_get_current_time_us() - start;
    printf("Throughput: %.0f tasks/sec\n",
           1000000.0 / (elapsed / 1000000.0));
    
    thread_pool_destroy(pool);
}
```

### 9.3 压力测试

```c
void test_thread_pool_stress(void) {
    ThreadPool_t* pool = thread_pool_create_with_threads(8, 16);
    
    const int THREAD_COUNT = 100;
    const int TASKS_PER_THREAD = 1000;
    
    // 多线程并发提交任务
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_create(submitter_thread, pool);
    }
    
    thread_pool_shutdown(pool);
    thread_pool_destroy(pool);
}
```

## 10. 未来扩展

### 10.1 计划功能

- WorkStealing：工作窃取线程池
- 定时任务：延迟执行任务
- 任务取消：取消已提交但未执行的任务
- 任务分组：相关任务分配到同一线程

### 10.2 性能优化

- 线程池分片：减少锁竞争
- NUMA感知：NUMA节点亲和性
- 协程支持：协程 + 线程池混合模型
- 无锁队列：完全无锁实现
