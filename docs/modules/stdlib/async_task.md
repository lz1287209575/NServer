# AsyncTask 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: AsyncTask（异步任务）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - ThreadPool（线程池）
  - Mutex（互斥锁）
  - Condition（条件变量）

### 1.2 设计目标
- 提供异步任务执行机制
- 支持任务取消
- 支持任务优先级
- 支持任务依赖
- 线程安全

### 1.3 核心功能
- 创建和销毁异步任务
- 提交任务到线程池
- 取消任务
- 查询任务状态
- 等待任务完成

## 2. 数据结构设计

```c
typedef enum AsyncTaskState {
    ASYNC_TASK_PENDING,    // 待执行
    ASYNC_TASK_RUNNING,    // 执行中
    ASYNC_TASK_COMPLETED,  // 已完成
    ASYNC_TASK_FAILED,     // 失败
    ASYNC_TASK_CANCELLED    // 已取消
} AsyncTaskState;

typedef void (*async_task_func_t)(void* arg, void* result);

typedef struct AsyncTask {
    uint64_t task_id;
    async_task_func_t func;
    void* arg;
    void* result;
    size_t result_size;
    AsyncTaskState state;
    int priority;
    mutex_t mutex;
    condition_t cond;
    atomic_int_t ref_count;
    int64_t submit_time;
    int64_t start_time;
    int64_t finish_time;
    bool is_cancelled;
} AsyncTask;

typedef struct AsyncTaskStats {
    AsyncTaskState state;
    int priority;
    int64_t run_time_ms;
    int64_t wait_time_ms;
    bool is_cancelled;
} AsyncTaskStats;
```

## 3. 核心接口设计

```c
int async_task_init(AsyncTask* task, async_task_func_t func, void* arg, 
                      size_t result_size, const char* name);
int async_task_cleanup(AsyncTask* task);
int async_task_execute(AsyncTask* task);
int async_task_cancel(AsyncTask* task);
AsyncTaskState async_task_get_state(AsyncTask* task);
int async_task_wait(AsyncTask* task, int64_t timeout_ms);
void* async_task_get_result(AsyncTask* task);
int async_task_get_stats(AsyncTask* task, AsyncTaskStats* stats);
```

## 4. 使用示例

```c
void task_func(void* arg, void* result) {
    int* input = (int*)arg;
    *(int*)result = *input * 2;
}

AsyncTask task;
async_task_init(&task, task_func, &input, sizeof(int), "doubling");
async_task_execute(&task);

async_task_wait(&task, -1);
int* result = (int*)async_task_get_result(&task);

async_task_cleanup(&task);
```

## 5. 实现细节
- 基于ThreadPool执行
- 状态机管理
- 条件变量等待
