# DelayQueue 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: DelayQueue（延迟队列）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - TimerHeap（定时器堆）
  - PriorityQueue（优先队列）
  - Mutex（互斥锁）

### 1.2 设计目标
- 提供延迟队列数据结构
- 支持延迟插入元素
- 支持时间到自动取出
- 高效的插入和删除

### 1.3 核心功能
- 创建和销毁延迟队列
- 延迟插入元素
- 获取到期元素
- 批量操作

## 2. 数据结构设计

```c
typedef struct DelayQueueItem {
    void* data;
    int64_t expire_time_ns;
    int64_t priority;
} DelayQueueItem;

typedef struct DelayQueue {
    TimerHeap heap;
    mutex_t mutex;
    char name[64];
    int64_t total_items;
    int64_t expired_items;
} DelayQueue;

typedef struct DelayQueueStats {
    int size;
    int64_t total_items;
    int64_t expired_items;
    int64_t avg_delay_ms;
} DelayQueueStats;
```

## 3. 核心接口设计

```c
int delay_queue_init(DelayQueue* queue, const char* name);
int delay_queue_destroy(DelayQueue* queue);
int delay_queue_put(DelayQueue* queue, void* data, int64_t delay_ms, int64_t priority);
void* delay_queue_take(DelayQueue* queue, int64_t timeout_ms);
void* delay_queue_peek(DelayQueue* queue);
int delay_queue_take_expired(DelayQueue* queue, void** items, int max_count);
int delay_queue_get_stats(DelayQueue* queue, DelayQueueStats* stats);
```

## 4. 使用示例

```c
DelayQueue queue;
delay_queue_init(&queue, "my_queue");

// 5秒后处理
delay_queue_put(&queue, data1, 5000, 0);
delay_queue_put(&queue, data2, 3000, 0);

// 获取到期元素
void* item = delay_queue_take(&queue, 10000);

// 批量获取
void* items[100];
int count = delay_queue_take_expired(&queue, items, 100);

delay_queue_destroy(&queue);
```

## 5. 实现细节
基于TimerHeap实现，使用expire_time作为排序键。
