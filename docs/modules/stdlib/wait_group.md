# WaitGroup 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: WaitGroup（协程等待组）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - CoroutineScheduler（协程调度器）
  - Mutex（互斥锁）
  - Condition（条件变量）

### 1.2 设计目标
- 提供协程等待同步机制
- 支持添加和完成计数
- 支持等待所有协程完成
- 支持超时等待
- 线程安全

### 1.3 核心功能
- 创建和销毁等待组
- 添加等待任务
- 标记任务完成
- 等待所有任务
- 超时等待

## 2. 数据结构设计

```c
typedef struct WaitGroup {
    atomic_int_t count;
    mutex_t mutex;
    condition_t cond;
    char name[64];
    int64_t total_tasks;
    int64_t completed_tasks;
} WaitGroup;

typedef struct WaitGroupStats {
    int count;
    int64_t total_tasks;
    int64_t completed_tasks;
    int64_t waiting_threads;
} WaitGroupStats;
```

## 3. 核心接口设计

```c
int wait_group_init(WaitGroup* wg, const char* name);
int wait_group_destroy(WaitGroup* wg);
int wait_group_add(WaitGroup* wg, int delta);
int wait_group_done(WaitGroup* wg);
int wait_group_wait(WaitGroup* wg);
int wait_group_wait_timeout(WaitGroup* wg, int64_t timeout_ms);
int wait_group_get_stats(WaitGroup* wg, WaitGroupStats* stats);
```

## 4. 使用示例

```c
WaitGroup wg;
wait_group_init(&wg, "my_wg");

// 添加10个任务
wait_group_add(&wg, 10);

// 启动协程
for (int i = 0; i < 10; i++) {
    coroutine_start(worker_func, &wg);
}

// 等待完成
wait_group_wait(&wg);

wait_group_destroy(&wg);
```

## 5. 实现细节
- 原子计数器
- 条件变量阻塞
- FIFO等待
