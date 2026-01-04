# Semaphore 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Semaphore（信号量）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Atomic（原子操作）
  - Thread（线程）
- **被依赖模块**: 
  - ThreadPool（线程池）
  - ConnectionManager（连接管理）
  - 所有需要限流的模块

### 1.2 设计目标
- 提供高效的信号量同步原语
- 支持计数信号量
- 实现资源限流和访问控制
- 支持超时等待
- 提供公平调度机制

### 1.3 核心功能
- 信号量初始化和销毁
- 获取信号量（P操作）
- 释放信号量（V操作）
- 带超时的等待
- 批量获取和释放
- 信号量统计

## 2. 数据结构设计

### 2.1 Semaphore（信号量）
```c
typedef struct Semaphore {
    atomic_int_t count;            // 当前计数
    atomic_int_t max_count;        // 最大计数
    mutex_t mutex;                 // 保护条件变量
    condition_t cond;               // 条件变量
    char name[64];                 // 信号量名称
    int64_t wait_count;            // 等待线程数
    int64_t total_waits;           // 总等待次数
    int64_t total_signals;         // 总信号次数
} Semaphore;
```

### 2.2 SemaphoreConfig（配置）
```c
typedef struct SemaphoreConfig {
    int initial_count;             // 初始计数
    int max_count;                 // 最大计数
    const char* name;             // 名称
    bool is_fair;                 // 是否公平调度
} SemaphoreConfig;
```

### 2.3 SemaphoreWaitResult（等待结果）
```c
typedef enum SemaphoreWaitResult {
    SEMAPHORE_WAIT_SUCCESS,        // 成功获取
    SEMAPHORE_WAIT_TIMEOUT,        // 超时
    SEMAPHORE_WAIT_INTERRUPTED,     // 被中断
    SEMAPHORE_WAIT_ERROR           // 错误
} SemaphoreWaitResult;
```

### 2.4 SemaphoreStats（统计）
```c
typedef struct SemaphoreStats {
    int current_count;             // 当前计数
    int max_count;                 // 最大计数
    int64_t total_waits;           // 总等待次数
    int64_t total_signals;         // 总信号次数
    int64_t wait_count;            // 当前等待线程数
    int64_t max_wait_count;        // 最大等待线程数
    double avg_wait_time_ms;       // 平均等待时间
} SemaphoreStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 初始化信号量
int semaphore_init(Semaphore* sem, SemaphoreConfig* config);

// 销毁信号量
int semaphore_destroy(Semaphore* sem);

// 重置信号量
int semaphore_reset(Semaphore* sem, int count);
```

### 3.2 基础操作
```c
// 获取信号量（P操作）
int semaphore_wait(Semaphore* sem);

// 释放信号量（V操作）
int semaphore_signal(Semaphore* sem);

// 尝试获取信号量（非阻塞）
int semaphore_try_wait(Semaphore* sem);

// 批量获取信号量
int semaphore_wait_multiple(Semaphore* sem, int count);

// 批量释放信号量
int semaphore_signal_multiple(Semaphore* sem, int count);
```

### 3.3 超时等待
```c
// 等待信号量（带超时）
SemaphoreWaitResult semaphore_timed_wait(Semaphore* sem, int64_t timeout_ms);

// 等待多个信号量（带超时）
SemaphoreWaitResult semaphore_timed_wait_multiple(Semaphore* sem, 
                                                      int count,
                                                      int64_t timeout_ms);
```

### 3.4 查询和统计
```c
// 获取当前计数
int semaphore_get_count(Semaphore* sem);

// 获取最大计数
int semaphore_get_max_count(Semaphore* sem);

// 获取统计信息
int semaphore_get_stats(Semaphore* sem, SemaphoreStats* stats);

// 重置统计信息
int semaphore_reset_stats(Semaphore* sem);

// 检查是否有等待线程
bool semaphore_has_waiters(Semaphore* sem);
```

### 3.5 信号量控制
```c
// 设置最大计数
int semaphore_set_max_count(Semaphore* sem, int max_count);

// 调整当前计数（不阻塞）
int semaphore_adjust_count(Semaphore* sem, int delta);

// 检查是否已销毁
bool semaphore_is_destroyed(Semaphore* sem);
```

## 4. 架构设计

### 4.1 信号量架构图
```
┌─────────────────────────────────────────────────────────┐
│                  Semaphore Module                       │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Semaphore Object                     │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Count (Atomic)                          │        │
│  │  • Max Count                              │        │
│  │  • Mutex                                  │        │
│  │  • Condition Variable                      │        │
│  │  • Name                                   │        │
│  │  • Wait Count                             │        │
│  │  • Statistics                             │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Operations                            │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Wait / Signal                             │        │
│  │  Try Wait                                  │        │
│  │  Timed Wait                                │        │
│  │  Wait Multiple                            │        │
│  │  Signal Multiple                          │        │
│  │  Adjust Count                             │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Wait Queue                            │        │
│  │  (FIFO for fairness)                        │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Thread A ──▶ Waiting                       │        │
│  │  Thread B ──▶ Waiting                       │        │
│  │  Thread C ──▶ Waiting                       │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ tracked by                                  │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Statistics                            │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Current Count                            │        │
│  │  • Total Waits                              │        │
│  │  • Total Signals                            │        │
│  │  • Wait Count                              │        │
│  │  • Max Wait Count                          │        │
│  │  • Avg Wait Time                           │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Atomic (Atomic Operations)                          │
│  • Thread (Thread Support)                             │
│  • Mutex (Synchronization)                             │
│  • Condition (Condition Variables)                      │
└─────────────────────────────────────────────────────────┘
```

### 4.2 等待流程图
```
semaphore_wait()
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Count        │
│  (count > 0)         │
└──────────────────────┘
         │
         │ count > 0?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Decrement Count     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Return 0
         │
         │ count <= 0
         ▼
      ┌──┴──┐
      │ No  │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Increment Wait     │
│  Count              │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Wait on Condition   │
│  (count > 0)         │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Decrement Wait     │
│  Count              │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Decrement Count     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Return 0
```

### 4.3 信号流程图
```
semaphore_signal()
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Max Count    │
│  (count < max_count) │
└──────────────────────┘
         │
         │ can increment?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Increment Count     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Signal Condition   │
│  (wake one waiter)   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Return 0
```

## 5. 实现细节

### 5.1 原子操作优化
- 使用atomic_int_t进行原子递增/递减
- 避免频繁加锁
- 快速路径: 当count > 0时，直接原子操作

### 5.2 条件变量等待
- 使用condition_t实现阻塞等待
- 避免忙等待
- 支持超时等待

### 5.3 公平调度
- FIFO等待队列
- 先到先服务
- 避免饥饿

### 5.4 批量操作
- 支持批量获取/释放
- 减少锁竞争
- 提高效率

### 5.5 统计信息
- 原子操作更新统计
- 避免锁开销
- 支持实时查询

### 5.6 错误处理
- 检查信号量是否已销毁
- 检查计数是否超限
- 提供清晰的错误码

## 6. 使用示例

### 6.1 基础使用
```c
// 初始化信号量
SemaphoreConfig config;
config.initial_count = 5;    // 最多5个并发
config.max_count = 5;
config.name = "connection_limit";
config.is_fair = true;

Semaphore sem;
semaphore_init(&sem, &config);

// 获取信号量
semaphore_wait(&sem);

// 访问资源
// ...

// 释放信号量
semaphore_signal(&sem);

// 销毁
semaphore_destroy(&sem);
```

### 6.2 资源池限流
```c
// 创建资源池信号量（最多10个资源）
Semaphore pool_sem;
SemaphoreConfig config = {10, 10, "resource_pool", true};
semaphore_init(&pool_sem, &config);

// 线程函数
void* worker_thread(void* arg) {
    // 获取资源
    semaphore_wait(&pool_sem);
    
    // 使用资源
    printf("Worker %lu using resource\n", thread_id());
    sleep(1);
    
    // 释放资源
    semaphore_signal(&pool_sem);
    
    return NULL;
}

// 创建多个线程
// ...
```

### 6.3 超时等待
```c
// 带超时的等待
SemaphoreWaitResult result = semaphore_timed_wait(&sem, 5000); // 5秒超时
if (result == SEMAPHORE_WAIT_SUCCESS) {
    printf("Acquired semaphore\n");
    // 使用资源
    semaphore_signal(&sem);
} else if (result == SEMAPHORE_WAIT_TIMEOUT) {
    printf("Timeout waiting for semaphore\n");
} else {
    printf("Error waiting for semaphore\n");
}
```

### 6.4 生产者-消费者模式
```c
// 缓冲区信号量
Semaphore empty_slots;
Semaphore full_slots;
Semaphore mutex;
int buffer[BUFFER_SIZE];
int in = 0, out = 0;

// 初始化
SemaphoreConfig empty_config = {BUFFER_SIZE, BUFFER_SIZE, "empty", true};
SemaphoreConfig full_config = {0, BUFFER_SIZE, "full", true};
semaphore_init(&empty_slots, &empty_config);
semaphore_init(&full_slots, &full_config);
semaphore_init(&mutex, &(SemaphoreConfig){1, 1, "mutex", true});

// 生产者
void producer(int item) {
    semaphore_wait(&empty_slots);   // 等待空槽
    semaphore_wait(&mutex);          // 获取互斥锁
    
    buffer[in] = item;
    in = (in + 1) % BUFFER_SIZE;
    
    semaphore_signal(&mutex);        // 释放互斥锁
    semaphore_signal(&full_slots);   // 通知有数据
}

// 消费者
int consumer() {
    semaphore_wait(&full_slots);     // 等待数据
    semaphore_wait(&mutex);          // 获取互斥锁
    
    int item = buffer[out];
    out = (out + 1) % BUFFER_SIZE;
    
    semaphore_signal(&mutex);        // 释放互斥锁
    semaphore_signal(&empty_slots);   // 通知有空间
    
    return item;
}
```

### 6.5 获取统计信息
```c
// 获取统计
SemaphoreStats stats;
semaphore_get_stats(&sem, &stats);

printf("Semaphore Statistics:\n");
printf("  Current Count: %d\n", stats.current_count);
printf("  Max Count: %d\n", stats.max_count);
printf("  Total Waits: %ld\n", stats.total_waits);
printf("  Total Signals: %ld\n", stats.total_signals);
printf("  Wait Count: %ld\n", stats.wait_count);
printf("  Max Wait Count: %ld\n", stats.max_wait_count);
printf("  Avg Wait Time: %.2f ms\n", stats.avg_wait_time_ms);
```

## 7. 性能优化

### 7.1 原子快速路径
- 当count > 0时，使用原子操作直接获取
- 避免锁和条件变量开销

### 7.2 减少锁持有时间
- 快速释放锁
- 避免在持有锁时执行耗时操作

### 7.3 批量操作
- 支持批量获取/释放
- 减少锁竞争次数

### 7.4 缓存友好
- 数据结构紧凑
- 减少缓存未命中

### 7.5 公平性优化
- FIFO队列
- 避免线程饥饿

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 使用mutex保护临界区
- 使用condition变量进行等待

### 8.2 锁策略
- 细粒度锁: 只在必要时加锁
- 短临界区: 快速释放锁
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `semaphore_wait()` - 线程安全
- `semaphore_signal()` - 线程安全
- `semaphore_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和销毁
- 基础等待和信号
- 超时等待
- 批量操作
- 统计信息

### 9.2 并发测试
- 多线程并发等待
- 多线程并发信号
- 公平性测试
- 饥饿测试

### 9.3 性能测试
- 吞吐量测试
- 延迟测试
- 锁竞争测试

### 9.4 压力测试
- 大量线程竞争
- 长时间运行
- 边界条件

## 10. 信号量扩展

### 10.1 命名信号量
- 进程间共享
- 文件系统映射
- 跨进程同步

### 10.2 优先级继承
- 优先级继承协议
- 避免优先级反转
- 实时系统支持

### 10.3 可调整信号量
- 动态调整最大计数
- 运行时重新配置
- 热更新支持

### 10.4 监控和调试
- 实时监控
- 死锁检测
- 性能分析

### 10.5 未来特性
- 集成事件循环
- 异步等待
- 协程支持
