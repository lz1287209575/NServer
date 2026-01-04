# Future 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Future（Future对象）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Promise（Promise对象）
  - Mutex（互斥锁）
  - Condition（条件变量）

### 1.2 设计目标
- 提供Future异步结果获取
- 支持等待结果
- 支持链式调用
- 支持超时等待
- 线程安全

### 1.3 核心功能
- 创建和销毁Future
- 等待结果
- 获取值或异常
- 注册回调
- 检查状态

## 2. 数据结构设计

```c
typedef struct Future {
    Promise* promise;
    char name[64];
} Future;

typedef struct FutureStats {
    PromiseState state;
    int64_t wait_time_ms;
    int64_t wait_count;
} FutureStats;
```

## 3. 核心接口设计

```c
Future* future_create(Promise* promise, const char* name);
int future_destroy(Future* future);
int future_wait(Future* future, int64_t timeout_ms);
int future_wait_for(Future* future, int64_t timeout_ms);
void* future_get_value(Future* future);
void* future_get_error(Future* future);
PromiseState future_get_state(Future* future);
bool future_is_ready(Future* future);
int future_get_stats(Future* future, FutureStats* stats);
```

## 4. 使用示例

```c
Promise* promise = promise_create(sizeof(int), 0, "my_promise");
Future* future = future_create(promise, "my_future");

// 在另一个线程fulfill
promise_fulfill(promise, &value);

// 等待结果
future_wait(future, -1);
int* result = (int*)future_get_value(future);
```

## 5. 实现细节
基于Promise实现，提供只读接口。
