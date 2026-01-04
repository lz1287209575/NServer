# Coroutine 模块设计文档

## 1. 模块概述

**模块名称**：Coroutine  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/coroutine.h`, `src/stdlib/src/coroutine.c`  
**职责**：提供协程支持，实现协作式多任务

### 1.1 设计目标

- 轻量级：协程栈小，内存占用少
- 高性能：用户态调度，无内核开销
- 协作式：主动让出CPU，无抢占
- 对称/非对称：支持两种协程模型
- 通道通信：协程间通过Channel通信

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 协程创建/销毁 | 动态创建协程，复用协程栈 |
| 协程调度 | 协程调度器管理协程切换 |
| 让出/恢复 | 协程主动让出和恢复 |
| 通道通信 | 协程间数据传递 |
| 等待组 | 协程同步 |
| 锁互斥 | 协程锁 |

## 2. 数据结构设计

### 2.1 协程结构

```c
typedef enum CoroutineState {
    COROUTINE_STATE_READY,     // 就绪
    COROUTINE_STATE_RUNNING,   // 运行中
    COROUTINE_STATE_SUSPENDED, // 挂起
    COROUTINE_STATE_FINISHED, // 已完成
    COROUTINE_STATE_ERROR     // 错误
} CoroutineState_t;

typedef struct Coroutine {
    uint64_t id;                      // 协程ID
    CoroutineState_t state;           // 状态
    void* stack_pointer;              // 栈指针
    void* stack_base;                 // 栈基址
    uint64_t stack_size;              // 栈大小
    void (*function)(struct Coroutine*); // 协程函数
    void* arg;                        // 协程参数
    struct Coroutine* caller;        // 调用者（非对称）
    void* yield_value;               // 让出值
    void* result;                    // 结果
} Coroutine_t;
```

### 2.2 协程上下文

```c
typedef struct CoroutineContext {
    // 保存的寄存器
#if defined(_WIN64)
    void* rip;      // 指令指针
    void* rsp;      // 栈指针
    void* rbp;      // 基址指针
    void* rbx;      // callee-saved
    void* r12;      // callee-saved
    void* r13;      // callee-saved
    void* r14;      // callee-saved
    void* r15;      // callee-saved
#elif defined(__x86_64__)
    void* rip;      // 指令指针
    void* rsp;      // 栈指针
    void* rbx;      // callee-saved
    void* r12;      // callee-saved
    void* r13;      // callee-saved
    void* r14;      // callee-saved
    void* r15;      // callee-saved
    void* rbp;      // 基址指针
#endif
} CoroutineContext_t;
```

### 2.3 协程调度器

```c
typedef struct CoroutineScheduler {
    Coroutine_t* current;            // 当前运行协程
    Coroutine_t* main;              // 主协程
    PriorityQueue_t* ready_queue;    // 就绪队列
    HashMap_t* all_coroutines;      // 所有协程
    uint64_t next_id;               // 下一个协程ID
    MemoryPool_t* stack_pool;        // 栈内存池
    volatile bool running;           // 运行状态
} CoroutineScheduler_t;
```

## 3. 核心接口设计

### 3.1 协程创建/销毁

```c
// 创建协程
Coroutine_t* coroutine_create(void (*func)(Coroutine_t*), void* arg, uint64_t stack_size);

// 创建协程（默认栈大小）
Coroutine_t* coroutine_create_default(void (*func)(Coroutine_t*), void* arg);

// 销毁协程
void coroutine_destroy(Coroutine_t* co);
```

### 3.2 协程操作

```c
// 让出协程（对称协程）
void coroutine_yield(Coroutine_t* co);

// 让出协程（带值）
void coroutine_yield_value(Coroutine_t* co, void* value);

// 恢复协程（对称协程）
void coroutine_resume(Coroutine_t* co);

// 获取让出值
void* coroutine_get_yield_value(Coroutine_t* co);

// 设置结果
void coroutine_set_result(Coroutine_t* co, void* result);
```

### 3.3 协程调度器

```c
// 创建调度器
CoroutineScheduler_t* coroutine_scheduler_create(void);

// 销毁调度器
void coroutine_scheduler_destroy(CoroutineScheduler_t* scheduler);

// 添加协程到调度器
int coroutine_schedule(CoroutineScheduler_t* scheduler, Coroutine_t* co);

// 运行调度器（阻塞，直到所有协程完成）
void coroutine_scheduler_run(CoroutineScheduler_t* scheduler);

// 运行一次（非阻塞）
void coroutine_scheduler_run_once(CoroutineScheduler_t* scheduler);

// 停止调度器
void coroutine_scheduler_stop(CoroutineScheduler_t* scheduler);
```

### 3.4 协程等待组

```c
typedef struct WaitGroup {
    Atomic_t counter;          // 计数器
    Condition_t* cond;         // 条件变量
    Mutex_t* mutex;            // 互斥锁
} WaitGroup_t;

// 创建等待组
WaitGroup_t* wait_group_create(void);

// 销毁等待组
void wait_group_destroy(WaitGroup_t* wg);

// 添加计数
void wait_group_add(WaitGroup_t* wg, int delta);

// 等待（计数为0）
void wait_group_wait(WaitGroup_t* wg);
```

### 3.5 协程通道

```c
typedef struct Channel {
    void** buffer;              // 环形缓冲区
    uint64_t capacity;          // 容量
    uint64_t size;              // 当前大小
    uint64_t head;              // 头指针
    uint64_t tail;              // 尾指针
    Mutex_t* mutex;             // 互斥锁
    Condition_t* not_empty;     // 非空条件
    Condition_t* not_full;      // 非满条件
} Channel_t;

// 创建通道
Channel_t* channel_create(uint64_t capacity);

// 销毁通道
void channel_destroy(Channel_t* ch);

// 发送（阻塞）
int channel_send(Channel_t* ch, void* value);

// 发送（非阻塞）
int channel_try_send(Channel_t* ch, void* value);

// 接收（阻塞）
void* channel_receive(Channel_t* ch);

// 接收（非阻塞）
int channel_try_receive(Channel_t* ch, void** value);
```

### 3.6 协程锁

```c
typedef struct CoroutineLock {
    Mutex_t* mutex;
    Coroutine_t* owner;
} CoroutineLock_t;

// 创建协程锁
CoroutineLock_t* coroutine_lock_create(void);

// 销毁协程锁
void coroutine_lock_destroy(CoroutineLock_t* lock);

// 加锁
void coroutine_lock_acquire(CoroutineLock_t* lock);

// 解锁
void coroutine_lock_release(CoroutineLock_t* lock);
```

## 4. 架构设计

### 4.1 协程模块架构

```
┌─────────────────────────────────────────────────┐
│              Coroutine Module                   │
├─────────────────────────────────────────────────┤
│  Coroutine Management                           │
│  - coroutine_create()                          │
│  - coroutine_yield/resume()                    │
├─────────────────────────────────────────────────┤
│  Coroutine Scheduler                            │
│  - schedule()                                 │
│  - run()                                      │
├─────────────────────────────────────────────────┤
│  Synchronization                              │
│  - WaitGroup                                  │
│  - Channel                                    │
│  - CoroutineLock                              │
├─────────────────────────────────────────────────┤
│  Context Switch                               │
│  - save/restore context                        │
└─────────────────────────────────────────────────┘
```

### 4.2 协程调度流程

```
┌─────────┐
│  Start  │
└────┬────┘
     │
     ↓
┌─────────────────┐
│  Get Next     │ <────────┐
│  Coroutine    │          │
└────┬──────────┘          │
     │                     │
     ↓                     │
┌─────────────────┐          │
│  Switch To     │          │
│  Coroutine    │          │
└────┬──────────┘          │
     │                     │
     ↓                     │
┌─────────────────┐          │
│  Execute       │          │
│  Coroutine    │          │
└────┬──────────┘          │
     │                     │
     ↓                     │
┌─────────────────┐          │
│  Yield/Finish  │ ────────┘
└────┬──────────┘
     │
     └──────────┬───────────┐
                │           │
                │           │
          ┌──────┴──────┐
          │ Has More?   │
          └──────┬──────┘
                 │
         ┌───────┴───────┐
         │ Yes     No     │
         ↓                ↓
┌─────────────┐  ┌─────────────┐
│ Continue    │  │  All Done   │
└─────────────┘  └─────────────┘
```

### 4.3 对称协程

```
Main Coroutine       Coroutine A       Coroutine B
       │                 │                 │
       │ resume(A)      │                 │
       │ ──────────────>│                 │
       │                 │ execute        │
       │                 │                 │
       │                 │ yield()         │
       │ <──────────────│                 │
       │ continue       │                 │
       │                 │                 │
       │ resume(B)      │                 │
       │ ──────────────────────────────>│
       │                 │ execute        │
       │                 │                 │
       │                 │ yield()         │
       │ <──────────────────────────────│
       │ continue       │                 │
```

### 4.4 通道通信

```
Coroutine A                    Coroutine B
       │                             │
       │ channel_send(value)          │
       │ ──────────────────────────> │
       │                             │ wait
       │                             │
       │                             │ receive
       │ <────────────────────────── │
       │ value                        │
       │                             │
       │ continue                     │ continue
```

## 5. 实现细节

### 5.1 协程创建

```c
Coroutine_t* coroutine_create(void (*func)(Coroutine_t*), void* arg, uint64_t stack_size) {
    Coroutine_t* co = malloc(sizeof(Coroutine_t));
    co->id = atomic_fetch_and_add(&scheduler->next_id, 1);
    co->state = COROUTINE_STATE_READY;
    co->function = func;
    co->arg = arg;
    
    // 分配栈空间
    co->stack_base = memory_pool_alloc(scheduler->stack_pool, stack_size);
    co->stack_pointer = (char*)co->stack_base + stack_size;
    co->stack_size = stack_size;
    
    // 初始化上下文
    coroutine_init_context(co);
    
    return co;
}
```

### 5.2 协程上下文切换

```c
// 保存当前协程上下文
static void coroutine_save_context(Coroutine_t* co, CoroutineContext_t* ctx) {
#if defined(_WIN64)
    asm volatile (
        "movq %%rbx, %0\n"
        "movq %%rbp, %1\n"
        "movq %%r12, %2\n"
        "movq %%r13, %3\n"
        "movq %%r14, %4\n"
        "movq %%r15, %5\n"
        "movq %%rsp, %6\n"
        "leaq 1f(%%rip), %0\n"
        : "=r"(ctx->rbx), "=r"(ctx->rbp), "=r"(ctx->r12),
          "=r"(ctx->r13), "=r"(ctx->r14), "=r"(ctx->r15),
          "=r"(ctx->rsp), "=r"(ctx->rip)
        :
        : "0"(ctx->rbx), "1"(ctx->rbp), "2"(ctx->r12),
          "3"(ctx->r13), "4"(ctx->r14), "5"(ctx->r15),
          "6"(ctx->rsp), "7"(ctx->rip)
        : "rbx", "rbp", "r12", "r13", "r14", "r15", "memory"
    );
    "1:\n");
#elif defined(__x86_64__)
    asm volatile (
        "mov %%rbx, %0\n"
        "mov %%rbp, %1\n"
        "mov %%r12, %2\n"
        "mov %%r13, %3\n"
        "mov %%r14, %4\n"
        "mov %%r15, %5\n"
        "mov %%rsp, %6\n"
        "leaq 1f(%%rip), %0\n"
        : "=m"(ctx->rbx), "=m"(ctx->rbp), "=m"(ctx->r12),
          "=m"(ctx->r13), "=m"(ctx->r14), "=m"(ctx->r15),
          "=m"(ctx->rsp), "=m"(ctx->rip)
        :
        : "memory"
    );
    "1:\n");
#endif
}

// 恢复协程上下文
static void coroutine_restore_context(const CoroutineContext_t* ctx) {
#if defined(_WIN64)
    asm volatile (
        "movq %0, %%rbx\n"
        "movq %1, %%rbp\n"
        "movq %2, %%r12\n"
        "movq %3, %%r13\n"
        "movq %4, %%r14\n"
        "movq %5, %%r15\n"
        "movq %6, %%rsp\n"
        "jmp *%7\n"
        :
        : "r"(ctx->rbx), "r"(ctx->rbp), "r"(ctx->r12),
          "r"(ctx->r13), "r"(ctx->r14), "r"(ctx->r15),
          "r"(ctx->rsp), "r"(ctx->rip)
        : "rbx", "rbp", "r12", "r13", "r14", "r15", "memory"
    );
#elif defined(__x86_64__)
    asm volatile (
        "mov %0, %%rbx\n"
        "mov %1, %%rbp\n"
        "mov %2, %%r12\n"
        "mov %3, %%r13\n"
        "mov %4, %%r14\n"
        "mov %5, %%r15\n"
        "mov %6, %%rsp\n"
        "jmp *%7\n"
        :
        : "r"(ctx->rbx), "r"(ctx->r13), "r"(ctx->r14),
          "r"(ctx->rsp), "r"(ctx->rip)
        : "rbx", "rbp", "r12", "r13", "r14", "r15", "memory"
    );
#endif
}
```

### 5.3 协程让出

```c
void coroutine_yield(Coroutine_t* co) {
    Coroutine_t* current = scheduler->current;
    
    // 保存当前协程上下文
    CoroutineContext_t current_ctx;
    coroutine_save_context(current, &current_ctx);
    
    // 保存上下文到协程结构
    current->context = current_ctx;
    
    // 切换到主协程
    scheduler->current = scheduler->main;
    coroutine_restore_context(&scheduler->main->context);
    
    // 让出后恢复
}

void coroutine_resume(Coroutine_t* co) {
    Coroutine_t* current = scheduler->current;
    
    // 保存当前协程上下文
    CoroutineContext_t current_ctx;
    coroutine_save_context(current, &current_ctx);
    current->context = current_ctx;
    
    // 切换到目标协程
    scheduler->current = co;
    coroutine_restore_context(&co->context);
}
```

### 5.4 通道实现

```c
int channel_send(Channel_t* ch, void* value) {
    mutex_lock(ch->mutex);
    
    while (ch->size >= ch->capacity) {
        // 通道满，等待
        condition_wait(ch->not_full, ch->mutex);
    }
    
    // 放入环形缓冲区
    ch->buffer[ch->tail] = value;
    ch->tail = (ch->tail + 1) % ch->capacity;
    ch->size++;
    
    // 通知接收者
    condition_signal(ch->not_empty);
    mutex_unlock(ch->mutex);
    
    return 0;
}

void* channel_receive(Channel_t* ch) {
    mutex_lock(ch->mutex);
    
    while (ch->size == 0) {
        // 通道空，等待
        condition_wait(ch->not_empty, ch->mutex);
    }
    
    // 从环形缓冲区取出
    void* value = ch->buffer[ch->head];
    ch->head = (ch->head + 1) % ch->capacity;
    ch->size--;
    
    // 通知发送者
    condition_signal(ch->not_full);
    mutex_unlock(ch->mutex);
    
    return value;
}
```

## 6. 使用示例

### 6.1 对称协程

```c
void coroutine_a(Coroutine_t* co) {
    for (int i = 0; i < 3; ++i) {
        printf("Coroutine A: %d\n", i);
        coroutine_yield(co);
    }
}

void coroutine_b(Coroutine_t* co) {
    for (int i = 0; i < 3; ++i) {
        printf("Coroutine B: %d\n", i);
        coroutine_yield(co);
    }
}

int main(void) {
    CoroutineScheduler_t* scheduler = coroutine_scheduler_create();
    
    // 创建协程
    Coroutine_t* co_a = coroutine_create_default(coroutine_a, NULL);
    Coroutine_t* co_b = coroutine_create_default(coroutine_b, NULL);
    
    // 添加到调度器
    coroutine_schedule(scheduler, co_a);
    coroutine_schedule(scheduler, co_b);
    
    // 运行调度器
    coroutine_scheduler_run(scheduler);
    
    // 销毁
    coroutine_scheduler_destroy(scheduler);
    return 0;
}
```

### 6.2 通道通信

```c
void producer(Coroutine_t* co) {
    Channel_t* ch = (Channel_t*)co->arg;
    
    for (int i = 0; i < 10; ++i) {
        int* value = malloc(sizeof(int));
        *value = i;
        channel_send(ch, value);
        printf("Produced: %d\n", i);
    }
    
    printf("Producer done\n");
}

void consumer(Coroutine_t* co) {
    Channel_t* ch = (Channel_t*)co->arg;
    
    for (int i = 0; i < 10; ++i) {
        int* value = (int*)channel_receive(ch);
        printf("Consumed: %d\n", *value);
        free(value);
    }
    
    printf("Consumer done\n");
}

int main(void) {
    CoroutineScheduler_t* scheduler = coroutine_scheduler_create();
    
    // 创建通道
    Channel_t* ch = channel_create(10);
    
    // 创建生产者和消费者协程
    Coroutine_t* producer_co = coroutine_create_default(producer, ch);
    Coroutine_t* consumer_co = coroutine_create_default(consumer, ch);
    
    // 添加到调度器
    coroutine_schedule(scheduler, producer_co);
    coroutine_schedule(scheduler, consumer_co);
    
    // 运行调度器
    coroutine_scheduler_run(scheduler);
    
    // 清理
    channel_destroy(ch);
    coroutine_scheduler_destroy(scheduler);
    return 0;
}
```

### 6.3 等待组

```c
void worker(Coroutine_t* co) {
    WaitGroup_t* wg = (WaitGroup_t*)co->arg;
    
    // 执行工作
    printf("Worker working...\n");
    sleep(1);
    
    // 减少计数
    wait_group_done(wg);
    
    printf("Worker done\n");
}

int main(void) {
    CoroutineScheduler_t* scheduler = coroutine_scheduler_create();
    
    // 创建等待组
    WaitGroup_t* wg = wait_group_create();
    
    // 创建多个worker协程
    const int WORKER_COUNT = 5;
    for (int i = 0; i < WORKER_COUNT; ++i) {
        wait_group_add(wg, 1);
        
        Coroutine_t* co = coroutine_create_default(worker, wg);
        coroutine_schedule(scheduler, co);
    }
    
    // 主协程等待所有worker完成
    wait_group_wait(wg);
    
    printf("All workers done\n");
    
    // 清理
    wait_group_destroy(wg);
    coroutine_scheduler_destroy(scheduler);
    return 0;
}
```

## 7. 性能优化

### 7.1 内存优化

- 协程池：复用协程对象
- 栈池：复用协程栈
- 小栈大小：默认8KB-16KB

### 7.2 上下文切换优化

- 寄存器缓存：只保存callee-saved寄存器
- 快速切换：直接操作栈指针
- 内联汇编：避免函数调用开销

### 7.3 调度优化

- 就绪队列：优先级队列
- 批量调度：一次调度多个协程
- 线程亲和性：绑定到特定CPU核心

## 8. 线程安全

### 8.1 并发模型

协程是单线程并发，但可以与线程配合：

```
Thread 1              Thread 2
       │                     │
       │ Coroutine 1         │
       │ Coroutine 2         │
       │ Coroutine 3         │
       │                     │
       │    ┌───────────────┤
       │    │  Coroutine    │
       │    │  Scheduler    │
       │    │  (Single      │
       │    │   Thread)     │
       │    └───────────────┘
       │                     │
       │ Coroutine 4         │
       │ Coroutine 5         │
       │ Coroutine 6         │
```

### 8.2 线程间通信

- 通道：协程间通信
- WaitGroup：跨线程等待
- 线程池：协程在线程池中运行

## 9. 测试策略

### 9.1 单元测试

```c
void test_coroutine_basic(void) {
    CoroutineScheduler_t* scheduler = coroutine_scheduler_create();
    
    int executed = 0;
    void test_co(Coroutine_t* co) {
        executed = 1;
    }
    
    Coroutine_t* co = coroutine_create_default(test_co, NULL);
    coroutine_schedule(scheduler, co);
    
    coroutine_scheduler_run(scheduler);
    
    assert(executed == 1);
    
    coroutine_scheduler_destroy(scheduler);
}
```

### 9.2 性能测试

```c
void test_coroutine_performance(void) {
    CoroutineScheduler_t* scheduler = coroutine_scheduler_create();
    
    const int COROUTINE_COUNT = 10000;
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < COROUTINE_COUNT; ++i) {
        Coroutine_t* co = coroutine_create_default(yield_coroutine, NULL);
        coroutine_schedule(scheduler, co);
    }
    
    coroutine_scheduler_run(scheduler);
    
    uint64_t elapsed = platform_get_current_time_us() - start;
    printf("Created and ran %d coroutines in %lu us\n",
           COROUTINE_COUNT, elapsed);
    
    coroutine_scheduler_destroy(scheduler);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 非对称协程：类似Python的生成器
- 协程池：预分配协程对象
- 异常处理：协程异常捕获和传播
- 栈增长：动态调整栈大小

### 10.2 性能优化

- M：N协程：N个协程在M个线程上运行
- 协程本地存储：协程特定的数据
- 协程组：一组协程的批量操作
- 性能分析：协程性能统计
