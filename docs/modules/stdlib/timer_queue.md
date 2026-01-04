# TimerQueue 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TimerQueue（定时器队列）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - TimerHeap（定时器堆）
  - LinkedList（双向链表）
  - Mutex（互斥锁）

### 1.2 设计目标
- 提供基于优先队列的定时器队列
- 支持按时间顺序处理定时器
- 支持批量操作
- 高效的插入和删除

### 1.3 核心功能
- 创建和销毁定时器队列
- 入队和出队定时器
- 批量操作
- 查询操作

## 2. 数据结构设计

```c
typedef struct TimerQueue {
    TimerHeap heap;
    LinkedList queue;
    mutex_t mutex;
    char name[64];
    int64_t total_enqueued;
    int64_t total_dequeued;
} TimerQueue;

typedef struct TimerQueueStats {
    int size;
    int64_t total_enqueued;
    int64_t total_dequeued;
    int64_t avg_wait_time_ms;
} TimerQueueStats;
```

## 3. 核心接口设计

```c
int timer_queue_init(TimerQueue* queue, const char* name);
int timer_queue_destroy(TimerQueue* queue);
int timer_queue_enqueue(TimerQueue* queue, Timer* timer);
Timer* timer_queue_dequeue(TimerQueue* queue);
Timer* timer_queue_peek(TimerQueue* queue);
int timer_queue_dequeue_all(TimerQueue* queue, Timer** timers, int max_count);
int timer_queue_get_stats(TimerQueue* queue, TimerQueueStats* stats);
```

## 4. 使用示例

```c
TimerQueue queue;
timer_queue_init(&queue, "my_queue");

// 入队
timer_queue_enqueue(&queue, timer1);
timer_queue_enqueue(&queue, timer2);

// 出队（最早到期的）
Timer* next = timer_queue_dequeue(&queue);

// 批量出队
Timer* timers[100];
int count = timer_queue_dequeue_all(&queue, timers, 100);

timer_queue_destroy(&queue);
```

## 5. 实现细节
基于TimerHeap和LinkedList实现，结合两者的优点。
