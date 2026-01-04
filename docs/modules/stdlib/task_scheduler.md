# TaskScheduler 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TaskScheduler（任务调度器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - ThreadPool（线程池）
  - PriorityQueque（优先队列）
  - Mutex（互斥锁）

### 1.2 设计目标
- 提供任务调度器
- 支持优先级调度
- 支持延迟调度
- 支持周期调度
- 高效的任务管理

### 1.3 核心功能
- 创建和销毁调度器
- 添加任务
- 取消任务
- 查询任务
- 调度策略

## 2. 数据结构设计

```c
typedef enum TaskPriority {
    TASK_PRIORITY_LOW,
    TASK_PRIORITY_NORMAL,
    TASK_PRIORITY_HIGH,
    TASK_PRIORITY_CRITICAL
} TaskPriority;

typedef enum TaskType {
    TASK_TYPE_IMMEDIATE,  // 立即执行
    TASK_TYPE_DELAYED,     // 延迟执行
    TASK_TYPE_RECURRING    // 周期执行
} TaskType;

typedef void (*task_func_t)(void* arg);

typedef struct ScheduledTask {
    uint64_t task_id;
    task_func_t func;
    void* arg;
    TaskPriority priority;
    TaskType type;
    int64_t schedule_time_ms;
    int64_t interval_ms;
    int max_runs;
    int runs;
    bool is_active;
} ScheduledTask;

typedef struct TaskScheduler {
    PriorityQueue* immediate_queue;
    TimerHeap* delayed_queue;
    HashMap* task_map;
    ThreadPool* thread_pool;
    mutex_t mutex;
    char name[64];
    int64_t total_tasks;
    int64_t active_tasks;
    bool is_running;
} TaskScheduler;

typedef struct TaskSchedulerStats {
    int64_t total_tasks;
    int64_t active_tasks;
    int64_t immediate_tasks;
    int64_t delayed_tasks;
    int64_t recurring_tasks;
} TaskSchedulerStats;
```

## 3. 核心接口设计

```c
int task_scheduler_init(TaskScheduler* scheduler, int thread_count, const char* name);
int task_scheduler_destroy(TaskScheduler* scheduler);
int task_scheduler_start(TaskScheduler* scheduler);
int task_scheduler_stop(TaskScheduler* scheduler);
uint64_t task_scheduler_schedule(TaskScheduler* scheduler, task_func_t func, 
                                   void* arg, TaskPriority priority);
uint64_t task_scheduler_schedule_delayed(TaskScheduler* scheduler, task_func_t func, 
                                           void* arg, TaskPriority priority, int64_t delay_ms);
uint64_t task_scheduler_schedule_recurring(TaskScheduler* scheduler, task_func_t func, 
                                            void* arg, TaskPriority priority, int64_t interval_ms, int max_runs);
int task_scheduler_cancel(TaskScheduler* scheduler, uint64_t task_id);
int task_scheduler_get_stats(TaskScheduler* scheduler, TaskSchedulerStats* stats);
```

## 4. 使用示例

```c
TaskScheduler scheduler;
task_scheduler_init(&scheduler, 4, "my_scheduler");
task_scheduler_start(&scheduler);

// 立即执行
task_scheduler_schedule(&scheduler, task_func, arg, TASK_PRIORITY_NORMAL);

// 延迟执行
task_scheduler_schedule_delayed(&scheduler, task_func, arg, TASK_PRIORITY_HIGH, 5000);

// 周期执行
task_scheduler_schedule_recurring(&scheduler, periodic_func, arg, TASK_PRIORITY_LOW, 1000, 10);

task_scheduler_stop(&scheduler);
task_scheduler_destroy(&scheduler);
```

## 5. 实现细节
- 立即任务：优先队列
- 延迟任务：定时器堆
- 周期任务：重新调度
