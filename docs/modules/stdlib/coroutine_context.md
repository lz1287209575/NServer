# CoroutineContext 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: CoroutineContext（协程上下文）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Platform（平台抽象）
  - MemoryAllocator（内存分配器）
- **被依赖模块**: 
  - CoroutineScheduler（协程调度器）
  - Channel（协程通道）
  - WaitGroup（协程等待组）

### 1.2 设计目标
- 提供协程上下文管理
- 支持协程创建和销毁
- 实现协程切换
- 保存和恢复协程状态
- 高效的上下文切换

### 1.3 核心功能
- 创建和销毁协程上下文
- 协程切换
- 保存和恢复寄存器
- 协程状态管理
- 栈管理

## 2. 数据结构设计

```c
typedef enum CoroutineState {
    COROUTINE_STATE_CREATED,   // 已创建
    COROUTINE_STATE_RUNNING,   // 运行中
    COROUTINE_STATE_SUSPENDED, // 暂停
    COROUTINE_STATE_FINISHED   // 已完成
} CoroutineState;

typedef void (*coroutine_func_t)(void* arg);

typedef struct CoroutineContext {
    void* stack_ptr;           // 栈指针
    void* stack_base;          // 栈基址
    size_t stack_size;         // 栈大小
    coroutine_func_t func;     // 协程函数
    void* arg;                 // 参数
    CoroutineState state;      // 状态
    uint64_t id;               // 协程ID
    char name[64];             // 名称
    int64_t switch_count;      // 切换次数
} CoroutineContext;

typedef struct CoroutineContextStats {
    CoroutineState state;
    int64_t switch_count;
    int64_t total_runtime_ns;
    int64_t total_suspend_time_ns;
    size_t stack_size;
    size_t stack_used;
} CoroutineContextStats;
```

## 3. 核心接口设计

```c
int coroutine_context_create(CoroutineContext* ctx, coroutine_func_t func, 
                               void* arg, size_t stack_size, const char* name);
int coroutine_context_destroy(CoroutineContext* ctx);
int coroutine_context_init(CoroutineContext* ctx, size_t stack_size);
int coroutine_context_cleanup(CoroutineContext* ctx);
int coroutine_context_switch(CoroutineContext* from, CoroutineContext* to);
int coroutine_context_yield(CoroutineContext* ctx);
int coroutine_context_resume(CoroutineContext* ctx);
CoroutineState coroutine_context_get_state(CoroutineContext* ctx);
bool coroutine_context_is_finished(CoroutineContext* ctx);
int coroutine_context_get_stats(CoroutineContext* ctx, CoroutineContextStats* stats);
```

## 4. 使用示例

```c
void coroutine_func(void* arg) {
    for (int i = 0; i < 5; i++) {
        printf("Coroutine: %d\n", i);
        coroutine_yield(&coroutine);
    }
}

CoroutineContext main_ctx, coroutine_ctx;
coroutine_context_init(&main_ctx, 0);
coroutine_context_create(&coroutine_ctx, coroutine_func, NULL, 8192, "my_coroutine");

coroutine_context_switch(&main_ctx, &coroutine_ctx);
```

## 5. 实现细节
- 使用ucontext（POSIX）或Fiber（Windows）
- 汇编优化上下文切换
- 动态栈分配
