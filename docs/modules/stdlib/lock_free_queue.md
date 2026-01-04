# LockFreeQueue 模块设计文档

## 1. 模块概述

**模块名称**：LockFreeQueue
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/lock_free_queue.h`, `src/stdlib/src/lock_free_queue.c`
**职责**：提供无锁队列，支持高并发场景

### 1.1 设计目标

- 无锁设计：基于CAS的无锁队列
- 高性能：低延迟的入队出队
- 跨平台：支持Windows/Linux/macOS
- 动态扩容：支持队列动态扩容
- 内存管理：高效内存复用

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 队列创建 | 创建无锁队列 |
| 入队操作 | 无锁入队 |
| 出队操作 | 无锁出队 |
| 队列状态 | 获取队列状态 |
| 内存管理 | 动态扩容/缩容 |

## 2. 数据结构设计

### 2.1 队列节点

```c
typedef struct QueueNode {
    void* data;                 // 数据指针
    struct QueueNode* next;    // 下一个节点
} QueueNode_t;
```

### 2.2 无锁队列

```c
typedef struct LockFreeQueue {
    volatile QueueNode_t* head;  // 头节点
    volatile QueueNode_t* tail;  // 尾节点

    size_t capacity;            // 容量
    size_t count;                // 当前元素数

    // 节点池（可选）
    ObjectPool_t* node_pool;    // 节点对象池

    volatile bool initialized;
} LockFreeQueue_t;
```

### 2.3 队列配置

```c
typedef struct LockFreeQueueConfig {
    size_t initial_capacity;    // 初始容量
    size_t max_capacity;        // 最大容量
    bool use_node_pool;        // 是否使用节点池
} LockFreeQueueConfig_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建无锁队列
LockFreeQueue_t* lock_free_queue_create(void);

// 创建无锁队列（指定配置）
LockFreeQueue_t* lock_free_queue_create_with_config(
    const LockFreeQueueConfig_t* config);

// 销毁无锁队列
void lock_free_queue_destroy(LockFreeQueue_t* queue);
```

### 3.2 队列操作

```c
// 入队（非阻塞）
int lock_free_queue_push(LockFreeQueue_t* queue, void* data);

// 入队（阻塞直到成功）
void lock_free_queue_push_blocking(LockFreeQueue_t* queue, void* data);

// 出队（非阻塞）
void* lock_free_queue_pop(LockFreeQueue_t* queue);

// 出队（阻塞直到有数据）
void* lock_free_queue_pop_blocking(LockFreeQueue_t* queue);

// 尝试出队（立即返回，不阻塞）
void* lock_free_queue_try_pop(LockFreeQueue_t* queue);
```

### 3.3 队列状态

```c
// 获取队列大小
size_t lock_free_queue_size(const LockFreeQueue_t* queue);

// 检查队列是否为空
bool lock_free_queue_is_empty(const LockFreeQueue_t* queue);

// 获取队列容量
size_t lock_free_queue_capacity(const LockFreeQueue_t* queue);
```

### 3.4 批量操作

```c
// 批量入队
int lock_free_queue_push_batch(LockFreeQueue_t* queue,
                                  void** data_array,
                                  size_t count);

// 批量出队
size_t lock_free_queue_pop_batch(LockFreeQueue_t* queue,
                                 void** data_array,
                                 size_t max_count);
```

## 4. 架构设计

### 4.1 LockFreeQueue架构

```
┌─────────────────────────────────────────┐
│         LockFreeQueue Module          │
├─────────────────────────────────────────┤
│  Queue Management                     │
│  - create/destroy                      │
│  - push/pop                           │
│  - push/pop blocking                 │
├─────────────────────────────────────────┤
│  Batch Operations                     │
│  - push_batch                          │
│  - pop_batch                           │
├─────────────────────────────────────────┤
│  State Query                            │
│  - size/is_empty/capacity           │
├─────────────────────────────────────────┤
│  Memory Management                     │
│  - node pool                          │
│  - dynamic expansion                 │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
CAS Operations  ObjectPool
（原子操作）       （节点池）
```

### 4.2 队列结构

```
LockFreeQueue (Michael-Scott Queue)

    head                    tail
     │                       │
     │                       │
     ▼                       ▼
    ┌───┐   ┌───┐   ┌───┐   ┌───┐
    │ A │──>│ B │──>│ C │──>│ D │──> NULL
    └───┘   └───┘   └───┘   └───┘
    │
    └─> dummy node (initially)

入队:  append to tail
出队:  remove from head
```

### 4.3 入队流程

```
lock_free_queue_push(queue, data)
        │
        ├─> 创建新节点
        │     node->data = data
        │     node->next = NULL
        │
        ├─> CAS循环
        │     ├─> 保存tail
        │     │     old_tail = queue->tail
        │     │
        │     ├─> 比较tail是否改变
        │     │     old_tail == queue->tail?
        │     │     ├─> Yes ──> 继续
        │     │     └─> No ──> 重试
        │     │
        │     └─> 设置old_tail->next
        │           CAS(old_tail->next, NULL, node)
        │           ├─> Success ──> 继续
        │           └─> Failed ──> 重试
        │
        ├─> CAS tail
        │     CAS(queue->tail, old_tail, node)
        │     ├─> Success ──> 完成
        │     └─> Failed ──> 帮助设置old_tail->next
        │
        └─> 返回
```

### 4.4 出队流程

```
lock_free_queue_pop(queue)
        │
        ├─> CAS循环
        │     ├─> 保存head
        │     │     old_head = queue->head
        │     │
        │     ├─> 获取下一个节点
        │     │     old_head_next = old_head->next
        │     │
        │     ├─> 检查是否为空
        │     │     old_head == queue->tail?
        │     │     ├─> Yes ──> 空队列
        │     │     │     └─> 返回NULL
        │     │     │
        │     │     └─> No ──> 继续
        │     │
        │     ├─> 比较head是否改变
        │     │     old_head == queue->head?
        │     │     ├─> Yes ──> 继续
        │     │     └─> No ──> 重试
        │     │
        │     └─> CAS head
        │           CAS(queue->head, old_head, old_head_next)
        │           ├─> Success ──> 继续
        │           └─> Failed ──> 重试
        │
        ├─> 获取数据
        │     data = old_head->data
        │
        ├─> 释放old_head
        │
        └─> 返回data
```

## 5. 实现细节

### 5.1 创建无锁队列

```c
LockFreeQueue_t* lock_free_queue_create(void) {
    LockFreeQueueConfig_t config;
    config.initial_capacity = 1024;
    config.max_capacity = SIZE_MAX;
    config.use_node_pool = false;

    return lock_free_queue_create_with_config(&config);
}

LockFreeQueue_t* lock_free_queue_create_with_config(
    const LockFreeQueueConfig_t* config) {

    LockFreeQueue_t* queue = malloc(sizeof(LockFreeQueue_t));
    if (!queue) return NULL;

    memset(queue, 0, sizeof(LockFreeQueue_t));

    // 创建哑节点
    QueueNode_t* dummy = malloc(sizeof(QueueNode_t));
    if (!dummy) {
        free(queue);
        return NULL;
    }

    dummy->data = NULL;
    dummy->next = NULL;

    // 初始化head和tail
    queue->head = dummy;
    queue->tail = dummy;

    queue->capacity = config->initial_capacity;
    queue->count = 0;

    // 创建节点池（如果需要）
    if (config->use_node_pool) {
        queue->node_pool = object_pool_create(sizeof(QueueNode_t), 100);
        if (!queue->node_pool) {
            free(dummy);
            free(queue);
            return NULL;
        }
    } else {
        queue->node_pool = NULL;
    }

    queue->initialized = true;

    return queue;
}
```

### 5.2 入队操作

```c
int lock_free_queue_push(LockFreeQueue_t* queue, void* data) {
    if (!queue || !data) return -1;

    // 创建新节点
    QueueNode_t* node;
    if (queue->node_pool) {
        node = (QueueNode_t*)object_pool_acquire(queue->node_pool);
        if (!node) return -1;
    } else {
        node = malloc(sizeof(QueueNode_t));
        if (!node) return -1;
    }

    node->data = data;
    node->next = NULL;

    QueueNode_t* old_tail;

    while (1) {
        // 保存tail
        old_tail = (QueueNode_t*)queue->tail;

        // 检查是否需要扩容
        if (queue->count >= queue->capacity) {
            // 尝试扩容（简单实现：返回错误）
            if (queue->node_pool) {
                object_pool_release(queue->node_pool, node);
            } else {
                free(node);
            }
            return -1;
        }

        // 设置old_tail->next
        QueueNode_t* old_tail_next = old_tail->next;
        if (old_tail_next != NULL) {
            // 帮助推进tail
            if (atomic_compare_exchange_ptr((volatile atomic_ptr_t*)&queue->tail,
                                         old_tail, old_tail_next)) {
                // tail已更新，重试
                continue;
            }
        } else {
            // CAS设置next
            if (!atomic_compare_exchange_ptr((volatile atomic_ptr_t*)&old_tail->next,
                                              old_tail_next, node)) {
                // 失败，重试
                continue;
            }
        }

        // CAS更新tail
        if (atomic_compare_exchange_ptr((volatile atomic_ptr_t*)&queue->tail,
                                             old_tail, node)) {
            // 成功
            atomic_fetch_add_int32((volatile atomic_int32_t*)&queue->count, 1);
            break;
        }

        // tail已更新，重试
    }

    return 0;
}
```

### 5.3 出队操作

```c
void* lock_free_queue_pop(LockFreeQueue_t* queue) {
    if (!queue) return NULL;

    QueueNode_t* old_head;
    QueueNode_t* old_tail;
    QueueNode_t* old_head_next;
    void* data = NULL;

    while (1) {
        // 保存head
        old_head = (QueueNode_t*)queue->head;

        // 检查是否为空
        old_tail = (QueueNode_t*)queue->tail;
        if (old_head == old_tail) {
            // 空队列
            return NULL;
        }

        // 获取下一个节点
        old_head_next = old_head->next;
        if (!old_head_next) {
            // tail还未更新，帮助推进tail
            continue;
        }

        // CAS更新head
        if (atomic_compare_exchange_ptr((volatile atomic_ptr_t*)&queue->head,
                                           old_head, old_head_next)) {
            // 成功
            data = old_head->data;
            atomic_fetch_sub_int32((volatile atomic_int32_t*)&queue->count, 1);

            // 释放old_head（如果是哑节点，需要处理）
            if (queue->node_pool) {
                object_pool_release(queue->node_pool, old_head);
            } else {
                free(old_head);
            }

            break;
        }

        // 失败，重试
    }

    return data;
}
```

### 5.4 批量入队

```c
int lock_free_queue_push_batch(LockFreeQueue_t* queue,
                                  void** data_array,
                                  size_t count) {
    if (!queue || !data_array || count == 0) return -1;

    size_t pushed = 0;

    for (size_t i = 0; i < count; i++) {
        int result = lock_free_queue_push(queue, data_array[i]);
        if (result != 0) {
            break;
        }
        pushed++;
    }

    return (int)pushed;
}
```

### 5.5 批量出队

```c
size_t lock_free_queue_pop_batch(LockFreeQueue_t* queue,
                                 void** data_array,
                                 size_t max_count) {
    if (!queue || !data_array || max_count == 0) return 0;

    size_t popped = 0;

    for (size_t i = 0; i < max_count; i++) {
        void* data = lock_free_queue_pop(queue);
        if (!data) {
            break;
        }
        data_array[i] = data;
        popped++;
    }

    return popped;
}
```

### 5.6 销毁队列

```c
void lock_free_queue_destroy(LockFreeQueue_t* queue) {
    if (!queue) return;

    // 释放所有节点
    QueueNode_t* node = (QueueNode_t*)queue->head;
    while (node) {
        QueueNode_t* next = node->next;

        if (queue->node_pool) {
            object_pool_release(queue->node_pool, node);
        } else {
            free(node);
        }

        node = next;
    }

    // 销毁节点池
    if (queue->node_pool) {
        object_pool_destroy(queue->node_pool);
    }

    free(queue);
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "lock_free_queue.h"

int main(void) {
    // 创建无锁队列
    LockFreeQueue_t* queue = lock_free_queue_create();

    // 入队
    int data1 = 42, data2 = 84, data3 = 126;
    lock_free_queue_push(queue, &data1);
    lock_free_queue_push(queue, &data2);
    lock_free_queue_push(queue, &data3);

    // 出队
    void* result;
    while ((result = lock_free_queue_pop(queue)) != NULL) {
        int* value = (int*)result;
        printf("Popped: %d\n", *value);
    }

    // 销毁队列
    lock_free_queue_destroy(queue);

    return 0;
}
```

### 6.2 多线程并发

```c
void* producer(void* arg) {
    LockFreeQueue_t* queue = (LockFreeQueue_t*)arg;

    for (int i = 0; i < 10000; i++) {
        int* data = malloc(sizeof(int));
        *data = i;

        while (lock_free_queue_push(queue, data) != 0) {
            // 队列满，等待
            thread_sleep(1);
        }
    }

    return NULL;
}

void* consumer(void* arg) {
    LockFreeQueue_t* queue = (LockFreeQueue_t*)arg;

    int total = 0;
    void* result;

    while ((result = lock_free_queue_pop(queue)) != NULL) {
        int* value = (int*)result;
        total += *value;
        free(value);
    }

    printf("Consumer total: %d\n", total);

    return NULL;
}

int main(void) {
    // 创建无锁队列
    LockFreeQueue_t* queue = lock_free_queue_create();

    // 创建生产者和消费者线程
    Thread_t* producers[4];
    Thread_t* consumers[4];

    for (int i = 0; i < 4; i++) {
        producers[i] = thread_create(producer, queue);
        consumers[i] = thread_create(consumer, queue);
    }

    // 等待生产者完成
    for (int i = 0; i < 4; i++) {
        thread_join(producers[i]);
    }

    // 等待消费者完成
    for (int i = 0; i < 4; i++) {
        thread_join(consumers[i]);
    }

    // 验证队列为空
    assert(lock_free_queue_is_empty(queue));

    lock_free_queue_destroy(queue);

    return 0;
}
```

### 6.3 节点池

```c
int main(void) {
    // 创建使用节点池的队列
    LockFreeQueueConfig_t config;
    config.initial_capacity = 1000;
    config.max_capacity = 10000;
    config.use_node_pool = true;

    LockFreeQueue_t* queue = lock_free_queue_create_with_config(&config);

    // 大量入队出队
    for (int i = 0; i < 100000; i++) {
        int* data = malloc(sizeof(int));
        *data = i;

        lock_free_queue_push(queue, data);

        void* result = lock_free_queue_pop(queue);
        if (result) {
            free(result);
        }
    }

    lock_free_queue_destroy(queue);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 无锁设计：避免锁竞争
- CAS操作：硬件原子指令
- 节点池：复用节点对象
- 帮助推进：帮助更新tail指针

### 7.2 性能考虑

- 入队开销：~10-50ns（无竞争）
- 出队开销：~10-50ns（无竞争）
- 竞争开销：随线程数增加
- 内存开销：每个节点2个指针

## 8. 线程安全

### 8.1 并发模型

- 完全无锁：基于CAS的原子操作
- 无死锁：不会死锁
- 顺序一致性：保证数据的最终一致性

## 9. 测试策略

### 9.1 单元测试

```c
void test_lock_free_queue_basic(void) {
    LockFreeQueue_t* queue = lock_free_queue_create();

    int data1 = 42, data2 = 84;

    // 入队
    assert(lock_free_queue_push(queue, &data1) == 0);
    assert(lock_free_queue_push(queue, &data2) == 0);

    // 出队
    void* result1 = lock_free_queue_pop(queue);
    void* result2 = lock_free_queue_pop(queue);

    assert(result1 == &data1);
    assert(result2 == &data2);

    // 验证为空
    assert(lock_free_queue_is_empty(queue));

    lock_free_queue_destroy(queue);
}
```

### 9.2 并发测试

```c
void test_lock_free_queue_concurrent(void) {
    LockFreeQueue_t* queue = lock_free_queue_create();

    const int THREAD_COUNT = 10;
    const int PER_THREAD = 10000;

    // 创建生产者和消费者
    Thread_t* producers[THREAD_COUNT];
    Thread_t* consumers[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        producers[i] = thread_create(producer, queue);
        consumers[i] = thread_create(consumer, queue);
    }

    // 等待完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(producers[i]);
    }

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(consumers[i]);
    }

    // 验证队列为空
    assert(lock_free_queue_is_empty(queue));

    lock_free_queue_destroy(queue);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 动态扩容：自动扩容队列
- 优先级队列：支持优先级
- 阻塞操作：完整的阻塞API
- 监控统计：队列使用统计

### 10.2 性能优化

- 批量CAS：批量CAS操作
- NUMA感知：NUMA架构优化
- 缓存优化：更优的缓存布局
- 无锁分配：无锁节点分配
