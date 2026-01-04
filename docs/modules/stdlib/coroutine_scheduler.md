# CoroutineScheduler 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: CoroutineScheduler（协程调度器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - CoroutineContext（协程上下文）
  - Mutex（互斥锁）
  - Thread（线程）

### 1.2 设计目标
- 提供协程调度器
- 支持多线程调度
- 实现抢占式调度
- 支持公平调度
- 高效的协程切换

### 1.3 核心功能
- 创建和销毁调度器
- 添加和移除协程
- 协程调度
- 工作窃取
- 调度策略

## 2. 数据结构设计

```c
typedef struct CoroutineQueue {
    CoroutineContext** contexts;
    int capacity;
    int size;
    mutex_t mutex;
} CoroutineQueue;

typedef struct WorkerThread {
    thread_t thread;
    int worker_id;
    CoroutineQueue* local_queue;
    CoroutineScheduler* scheduler;
    bool is_running;
} WorkerThread;

typedef struct CoroutineScheduler {
    WorkerThread* workers;
    int worker_count;
    CoroutineQueue** queues;
    int queue_count;
    mutex_t global_mutex;
    CoroutineContext* current;
    int64_t total_switches;
    char name[64];
    bool is_running;
} CoroutineScheduler;

typedef struct CoroutineSchedulerStats {
    int worker_count;
    int64_t total_coroutines;
    int64_t active_coroutines;
    int64_t total_switches;
    double avg_switch_time_ns;
} CoroutineSchedulerStats;
```

## 3. 核心接口设计

```c
int coroutine_scheduler_init(CoroutineScheduler* scheduler, int worker_count, const char* name);
int coroutine_scheduler_destroy(CoroutineScheduler* scheduler);
int coroutine_scheduler_start(CoroutineScheduler* scheduler);
int coroutine_scheduler_stop(CoroutineScheduler* scheduler);
int coroutine_scheduler_add(CoroutineScheduler* scheduler, CoroutineContext* ctx);
int coroutine_scheduler_remove(CoroutineScheduler* scheduler, uint64_t coroutine_id);
int coroutine_scheduler_yield(CoroutineScheduler* scheduler);
int coroutine_scheduler_resume(CoroutineScheduler* scheduler, uint64_t coroutine_id);
int coroutine_scheduler_get_stats(CoroutineScheduler* scheduler, CoroutineSchedulerStats* stats);
```

## 4. 使用示例

```c
CoroutineScheduler scheduler;
coroutine_scheduler_init(&scheduler, 4, "my_scheduler");
coroutine_scheduler_start(&scheduler);

CoroutineContext ctx;
coroutine_context_create(&ctx, func, NULL, 8192, "coroutine");
coroutine_scheduler_add(&scheduler, &ctx);

coroutine_scheduler_stop(&scheduler);
coroutine_scheduler_destroy(&scheduler);
```

## 5. 实现细节
- 工作窃取算法
- FIFO或优先级调度
- 抢占式调度
