# WorkStealingPool 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: WorkStealingPool（工作窃取池）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - ThreadPool（线程池）
  - Deque（双端队列）
  - Mutex（互斥锁）
  - Atomic（原子操作）

### 1.2 设计目标
- 提供工作窃取调度算法
- 提高线程利用率
- 减少负载不均衡
- 支持任务窃取
- 高效的任务分发

### 1.3 核心功能
- 创建和销毁工作窃取池
- 提交任务
- 窃取任务
- 工作线程管理
- 负载均衡

## 2. 数据结构设计

```c
typedef struct WorkerTask {
    task_func_t func;
    void* arg;
    uint64_t task_id;
    int priority;
} WorkerTask;

typedef struct WorkerQueue {
    WorkerTask* tasks;
    int capacity;
    int head;
    int tail;
    int size;
    mutex_t mutex;
} WorkerQueue;

typedef struct Worker {
    int worker_id;
    thread_t thread;
    WorkerQueue* local_queue;
    WorkStealingPool* pool;
    atomic_int_t is_active;
    int64_t tasks_completed;
    int64_t tasks_stolen;
} Worker;

typedef struct WorkStealingPool {
    Worker* workers;
    int worker_count;
    char name[64];
    atomic_int_t total_tasks;
    atomic_int_t active_tasks;
    atomic_int_t shutdown;
    mutex_t global_mutex;
    WorkerTask** global_queue;
    int global_queue_size;
} WorkStealingPool;

typedef struct WorkStealingPoolStats {
    int worker_count;
    int64_t total_tasks;
    int64_t active_tasks;
    int64_t completed_tasks;
    int64_t stolen_tasks;
    double avg_tasks_per_worker;
} WorkStealingPoolStats;
```

## 3. 核心接口设计

```c
// 创建和销毁
int work_stealing_pool_init(WorkStealingPool* pool, int worker_count, const char* name);
int work_stealing_pool_destroy(WorkStealingPool* pool);
int work_stealing_pool_start(WorkStealingPool* pool);
int work_stealing_pool_stop(WorkStealingPool* pool);

// 任务提交
int work_stealing_pool_submit(WorkStealingPool* pool, task_func_t func, void* arg);
int work_stealing_pool_submit_priority(WorkStealingPool* pool, task_func_t func, 
                                       void* arg, int priority);

// 任务窃取
WorkerTask* work_stealing_pool_steal(WorkStealingPool* pool, int thief_id);
WorkerTask* work_stealing_pool_steal_global(WorkStealingPool* pool);

// 查询
int work_stealing_pool_get_stats(WorkStealingPool* pool, WorkStealingPoolStats* stats);
int64_t work_stealing_pool_get_pending_count(WorkStealingPool* pool);
bool work_stealing_pool_is_running(WorkStealingPool* pool);
```

## 4. 使用示例

```c
// 创建工作窃取池
WorkStealingPool pool;
work_stealing_pool_init(&pool, 4, "my_pool");
work_stealing_pool_start(&pool);

// 提交任务
for (int i = 0; i < 100; i++) {
    work_stealing_pool_submit(&pool, worker_task, &data[i]);
}

// 等待完成
work_stealing_pool_stop(&pool);

// 获取统计
WorkStealingPoolStats stats;
work_stealing_pool_get_stats(&pool, &stats);

work_stealing_pool_destroy(&pool);
```

## 5. 实现细节
- 使用双端队列（Deque）作为本地队列
- 工作线程优先从本地队列取任务
- 本地队列为空时随机选择其他线程窃取
- 全局队列作为备份
- 原子操作实现无锁窃取
