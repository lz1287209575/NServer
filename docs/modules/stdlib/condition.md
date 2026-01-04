# Condition 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Condition（条件变量）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Mutex（互斥锁）
  - Thread（线程）
- **被依赖模块**: 
  - Semaphore（信号量）
  - ThreadPool（线程池）
  - 所有需要条件等待的模块

### 1.2 设计目标
- 提供高效的条件变量同步原语
- 实现线程间条件通知机制
- 支持等待超时
- 避免虚假唤醒
- 提供广播和单播通知

### 1.3 核心功能
- 条件变量初始化和销毁
- 等待条件（wait）
- 等待条件（带超时）
- 单播通知（signal）
- 广播通知（broadcast）
- 条件变量统计

## 2. 数据结构设计

### 2.1 Condition（条件变量）
```c
typedef struct Condition {
    pthread_cond_t cond;         // POSIX条件变量
    mutex_t* mutex;              // 关联的互斥锁
    char name[64];               // 条件变量名称
    int64_t wait_count;          // 等待线程数
    int64_t total_waits;         // 总等待次数
    int64_t total_signals;       // 总通知次数
    int64_t total_broadcasts;    // 总广播次数
} Condition;
```

### 2.2 ConditionConfig（配置）
```c
typedef struct ConditionConfig {
    const char* name;             // 名称
    bool is_fair;                 // 是否公平调度
} ConditionConfig;
```

### 2.3 ConditionWaitResult（等待结果）
```c
typedef enum ConditionWaitResult {
    CONDITION_WAIT_SUCCESS,       // 成功等待
    CONDITION_WAIT_TIMEOUT,       // 超时
    CONDITION_WAIT_INTERRUPTED,    // 被中断
    CONDITION_WAIT_ERROR          // 错误
} ConditionWaitResult;
```

### 2.4 ConditionStats（统计）
```c
typedef struct ConditionStats {
    int64_t wait_count;           // 当前等待线程数
    int64_t max_wait_count;       // 最大等待线程数
    int64_t total_waits;          // 总等待次数
    int64_t total_signals;        // 总通知次数
    int64_t total_broadcasts;     // 总广播次数
    int64_t timeout_count;        // 超时次数
    double avg_wait_time_ms;      // 平均等待时间
} ConditionStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 初始化条件变量
int condition_init(Condition* cond, mutex_t* mutex, ConditionConfig* config);

// 销毁条件变量
int condition_destroy(Condition* cond);

// 关联互斥锁
int condition_set_mutex(Condition* cond, mutex_t* mutex);
```

### 3.2 等待操作
```c
// 等待条件（会释放互斥锁）
int condition_wait(Condition* cond);

// 等待条件（带超时）
ConditionWaitResult condition_timed_wait(Condition* cond, int64_t timeout_ms);

// 等待条件（谓词版本，避免虚假唤醒）
int condition_wait_pred(Condition* cond, bool (*pred)(void* arg), void* arg);

// 等待条件（带超时和谓词）
ConditionWaitResult condition_timed_wait_pred(Condition* cond,
                                                      int64_t timeout_ms,
                                                      bool (*pred)(void* arg),
                                                      void* arg);
```

### 3.3 通知操作
```c
// 单播通知（唤醒一个等待线程）
int condition_signal(Condition* cond);

// 广播通知（唤醒所有等待线程）
int condition_broadcast(Condition* cond);
```

### 3.4 查询和统计
```c
// 获取等待线程数
int64_t condition_get_wait_count(Condition* cond);

// 检查是否有等待线程
bool condition_has_waiters(Condition* cond);

// 获取统计信息
int condition_get_stats(Condition* cond, ConditionStats* stats);

// 重置统计信息
int condition_reset_stats(Condition* cond);

// 获取关联的互斥锁
mutex_t* condition_get_mutex(Condition* cond);
```

### 3.5 条件变量控制
```c
// 检查是否已销毁
bool condition_is_destroyed(Condition* cond);

// 获取名称
const char* condition_get_name(Condition* cond);
```

## 4. 架构设计

### 4.1 条件变量架构图
```
┌─────────────────────────────────────────────────────────┐
│                  Condition Module                        │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Condition Variable                   │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • POSIX Condition Var                    │        │
│  │  • Associated Mutex                        │        │
│  │  • Name                                    │        │
│  │  • Wait Count                             │        │
│  │  • Statistics                             │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Operations                            │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Wait / Timed Wait                         │        │
│  │  Wait with Predicate                       │        │
│  │  Signal (Wake One)                          │        │
│  │  Broadcast (Wake All)                       │        │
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
│  │  • Wait Count                              │        │
│  │  • Max Wait Count                          │        │
│  │  • Total Waits                              │        │
│  │  • Total Signals                            │        │
│  │  • Total Broadcasts                         │        │
│  │  • Timeout Count                           │        │
│  │  • Avg Wait Time                           │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Mutex (Mutex Support)                               │
│  • Thread (Thread Support)                             │
│  • Platform (Platform Abstraction)                     │
└─────────────────────────────────────────────────────────┘
```

### 4.2 等待流程图
```
condition_wait()
         │
         ▼
┌──────────────────────┐
│  Check Mutex Held    │
└──────────────────────┘
         │
         │ mutex held?
         ▼
      ┌──┴──┐
      │ Yes │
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
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Wait on Condition  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Decrement Wait     │
│  Count              │
└──────────────────────┘
         │
         ▼
    Return 0
```

### 4.3 带谓词的等待流程图
```
condition_wait_pred(pred, arg)
         │
         ▼
┌──────────────────────┐
│  Call Predicate     │
│  pred(arg)           │
└──────────────────────┘
         │
         │ pred true?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
    Return Success
         │
         │ pred false
         ▼
      ┌──┴──┐
      │ No  │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  condition_wait()   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Call Predicate     │
│  (check again)      │
└──────────────────────┘
         │
         └─────▶ 循环直到pred true
```

### 4.4 通知流程图
```
condition_signal()
         │
         ▼
┌──────────────────────┐
│  Check Waiters      │
│  (wait_count > 0)    │
└──────────────────────┘
         │
         │ has waiters?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Signal Condition   │
│  (wake one waiter)   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (total_signals++)  │
└──────────────────────┘
         │
         ▼
    Return 0

condition_broadcast()
         │
         ▼
┌──────────────────────┐
│  Check Waiters      │
│  (wait_count > 0)    │
└──────────────────────┘
         │
         │ has waiters?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Broadcast Condition│
│  (wake all waiters)  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (total_broadcasts++)│
└──────────────────────┘
         │
         ▼
    Return 0
```

## 5. 实现细节

### 5.1 POSIX条件变量
- 使用pthread_cond_t
- 跨平台支持（Linux/macOS）
- Windows使用条件变量API

### 5.2 谓词模式
- 避免虚假唤醒
- 使用循环检查谓词
- 提供谓词版本API

### 5.3 公平调度
- FIFO等待队列
- 先到先服务
- 避免饥饿

### 5.4 超时处理
- 支持超时等待
- 使用相对时间
- 精确到毫秒

### 5.5 统计信息
- 原子操作更新统计
- 避免锁开销
- 支持实时查询

### 5.6 错误处理
- 检查互斥锁是否持有
- 检查条件变量是否已销毁
- 提供清晰的错误码

## 6. 使用示例

### 6.1 基础使用
```c
// 初始化条件变量
mutex_t mutex;
mutex_init(&mutex);

ConditionConfig config;
config.name = "work_done";
config.is_fair = true;

Condition cond;
condition_init(&cond, &mutex, &config);

// 生产者线程
void* producer_thread(void* arg) {
    mutex_lock(&mutex);
    
    // 生产数据
    data = produce_data();
    
    // 通知消费者
    condition_signal(&cond);
    
    mutex_unlock(&mutex);
    return NULL;
}

// 消费者线程
void* consumer_thread(void* arg) {
    mutex_lock(&mutex);
    
    // 等待条件
    condition_wait(&cond);
    
    // 消费数据
    consume_data(data);
    
    mutex_unlock(&mutex);
    return NULL;
}

// 清理
condition_destroy(&cond);
mutex_destroy(&mutex);
```

### 6.2 带谓词的等待（避免虚假唤醒）
```c
// 谓词函数
bool has_data(void* arg) {
    Queue* queue = (Queue*)arg;
    return queue->count > 0;
}

// 消费者线程
void* consumer_thread(void* arg) {
    Queue* queue = (Queue*)arg;
    
    mutex_lock(&queue->mutex);
    
    // 带谓词的等待（自动处理虚假唤醒）
    condition_wait_pred(&queue->cond, has_data, queue);
    
    // 消费数据
    int item = queue_dequeue(queue);
    
    mutex_unlock(&queue->mutex);
    
    return NULL;
}
```

### 6.3 超时等待
```c
// 带超时的等待
ConditionWaitResult result = condition_timed_wait(&cond, 5000); // 5秒超时
if (result == CONDITION_WAIT_SUCCESS) {
    printf("Condition satisfied\n");
    // 处理条件
} else if (result == CONDITION_WAIT_TIMEOUT) {
    printf("Timeout waiting for condition\n");
} else {
    printf("Error waiting for condition\n");
}
```

### 6.4 生产者-消费者模型（使用广播）
```c
typedef struct BoundedBuffer {
    int buffer[BUFFER_SIZE];
    int in, out, count;
    mutex_t mutex;
    Condition not_empty;
    Condition not_full;
} BoundedBuffer;

// 初始化
void buffer_init(BoundedBuffer* buf) {
    buf->in = buf->out = buf->count = 0;
    mutex_init(&buf->mutex);
    
    ConditionConfig config = {"not_empty", true};
    condition_init(&buf->not_empty, &buf->mutex, &config);
    
    config.name = "not_full";
    condition_init(&buf->not_full, &buf->mutex, &config);
}

// 生产者
void buffer_put(BoundedBuffer* buf, int item) {
    mutex_lock(&buf->mutex);
    
    // 等待缓冲区不满
    while (buf->count == BUFFER_SIZE) {
        condition_wait(&buf->not_full);
    }
    
    // 添加数据
    buf->buffer[buf->in] = item;
    buf->in = (buf->in + 1) % BUFFER_SIZE;
    buf->count++;
    
    // 通知消费者（广播，可能唤醒多个消费者）
    condition_broadcast(&buf->not_empty);
    
    mutex_unlock(&buf->mutex);
}

// 消费者
int buffer_get(BoundedBuffer* buf) {
    mutex_lock(&buf->mutex);
    
    // 等待缓冲区不空
    while (buf->count == 0) {
        condition_wait(&buf->not_empty);
    }
    
    // 取出数据
    int item = buf->buffer[buf->out];
    buf->out = (buf->out + 1) % BUFFER_SIZE;
    buf->count--;
    
    // 通知生产者（广播，可能唤醒多个生产者）
    condition_broadcast(&buf->not_full);
    
    mutex_unlock(&buf->mutex);
    
    return item;
}
```

### 6.5 获取统计信息
```c
// 获取统计
ConditionStats stats;
condition_get_stats(&cond, &stats);

printf("Condition Statistics:\n");
printf("  Wait Count: %ld\n", stats.wait_count);
printf("  Max Wait Count: %ld\n", stats.max_wait_count);
printf("  Total Waits: %ld\n", stats.total_waits);
printf("  Total Signals: %ld\n", stats.total_signals);
printf("  Total Broadcasts: %ld\n", stats.total_broadcasts);
printf("  Timeout Count: %ld\n", stats.timeout_count);
printf("  Avg Wait Time: %.2f ms\n", stats.avg_wait_time_ms);
```

## 7. 性能优化

### 7.1 快速路径
- 当没有等待者时，signal/broadcast快速返回
- 避免不必要的系统调用

### 7.2 减少锁竞争
- 短暂持有互斥锁
- 快速释放锁

### 7.3 谓词优化
- 避免重复唤醒
- 精确通知

### 7.4 公平性
- FIFO队列
- 避免饥饿

### 7.5 批量通知
- 支持广播
- 一次性唤醒多个等待者

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 必须在持有互斥锁的情况下调用wait
- signal/broadcast可以在任何线程调用

### 8.2 锁策略
- 必须先锁定互斥锁再调用wait
- wait会自动释放互斥锁
- wait返回后自动重新获取互斥锁

### 8.3 线程安全接口
- `condition_wait()` - 线程安全（必须在持有mutex时调用）
- `condition_signal()` - 线程安全
- `condition_broadcast()` - 线程安全
- `condition_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和销毁
- 基础等待和通知
- 超时等待
- 谓词等待
- 统计信息

### 9.2 并发测试
- 多线程并发等待
- 多线程并发通知
- 公平性测试
- 虚假唤醒测试

### 9.3 性能测试
- 吞吐量测试
- 延迟测试
- 锁竞争测试

### 9.4 压力测试
- 大量线程竞争
- 长时间运行
- 边界条件

## 10. 条件变量扩展

### 10.1 命名条件变量
- 进程间共享
- 文件系统映射
- 跨进程同步

### 10.2 优先级继承
- 优先级继承协议
- 避免优先级反转
- 实时系统支持

### 10.3 高级功能
- 支持等待多个条件变量
- 支持任意条件
- 可取消的等待

### 10.4 监控和调试
- 实时监控
- 死锁检测
- 性能分析

### 10.5 未来特性
- 集成事件循环
- 异步等待
- 协程支持
