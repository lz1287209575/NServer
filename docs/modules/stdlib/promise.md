# Promise 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Promise（Promise对象）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Mutex（互斥锁）
  - Condition（条件变量）
  - Atomic（原子操作）

### 1.2 设计目标
- 提供Promise/Future异步编程模型
- 支持值和异常
- 支持链式调用
- 支持回调机制
- 线程安全

### 1.3 核心功能
- 创建和销毁Promise
- 设置值或异常
- 注册回调
- 链式调用
- 等待结果

## 2. 数据结构设计

```c
typedef enum PromiseState {
    PROMISE_STATE_PENDING,   // 等待中
    PROMISE_STATE_FULFILLED,  // 已满足
    PROMISE_STATE_REJECTED    // 已拒绝
} PromiseState;

typedef void (*promise_then_callback_t)(void* value);
typedef void (*promise_catch_callback_t)(void* error);

typedef struct Promise {
    PromiseState state;
    void* value;
    size_t value_size;
    void* error;
    size_t error_size;
    promise_then_callback_t then_callback;
    promise_catch_callback_t catch_callback;
    void* callback_arg;
    mutex_t mutex;
    condition_t cond;
    atomic_int_t ref_count;
    char name[64];
} Promise;
```

## 3. 核心接口设计

```c
int promise_init(Promise* promise, size_t value_size, size_t error_size, const char* name);
int promise_cleanup(Promise* promise);
Promise* promise_create(size_t value_size, size_t error_size, const char* name);
int promise_destroy(Promise* promise);
int promise_fulfill(Promise* promise, void* value);
int promise_reject(Promise* promise, void* error);
int promise_then(Promise* promise, promise_then_callback_t callback, void* arg);
int promise_catch(Promise* promise, promise_catch_callback_t callback, void* arg);
int promise_wait(Promise* promise, int64_t timeout_ms);
PromiseState promise_get_state(Promise* promise);
void* promise_get_value(Promise* promise);
void* promise_get_error(Promise* promise);
```

## 4. 使用示例

```c
Promise* promise = promise_create(sizeof(int), sizeof(char*), "my_promise");

// 获取Future
Future* future = promise_get_future(promise);

// 在另一个线程中fulfill
promise_fulfill(promise, &value);

// 等待结果
promise_wait(promise, -1);
int* result = (int*)promise_get_value(promise);
```

## 5. 实现细节
- 状态机管理
- 条件变量同步
- 引用计数
