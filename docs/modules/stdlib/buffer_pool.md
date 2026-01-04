# BufferPool 模块设计文档

## 1. 模块概述

**模块名称**：BufferPool
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/buffer_pool.h`, `src/stdlib/src/buffer_pool.c`
**职责**：提供固定大小缓冲区的内存池，高效复用缓冲区

### 1.1 设计目标

- 快速分配：极低开销的缓冲区分配
- 内存复用：复用已分配的缓冲区
- 固定大小：固定大小缓冲区，减少碎片
- 线程安全：支持多线程并发访问
- 统计监控：缓冲区使用统计

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 缓冲池创建 | 创建固定大小的缓冲池 |
| 缓冲区获取 | 从池中获取缓冲区 |
| 缓冲区归还 | 将缓冲区归还到池 |
| 统计信息 | 获取池的使用统计 |
| 缩容/扩容 | 调整池的大小 |

## 2. 数据结构设计

### 2.1 缓冲区

```c
typedef struct Buffer {
    void* data;               // 数据指针
    size_t size;             // 缓冲区大小
    size_t used;             // 已使用大小
    bool in_use;             // 是否在使用中
} Buffer_t;
```

### 2.2 缓冲池

```c
typedef struct BufferPool {
    char name[64];           // 池名称
    size_t buffer_size;      // 缓冲区大小
    size_t initial_buffers;  // 初始缓冲区数
    size_t max_buffers;      // 最大缓冲区数
    size_t current_buffers;   // 当前缓冲区数

    // 缓冲区数组
    Buffer_t* buffers;       // 缓冲区数组
    Buffer_t* free_list;     // 空闲链表

    // 统计信息
    uint64_t total_allocs;   // 总分配次数
    uint64_t total_frees;    // 总释放次数
    uint64_t peak_used;      // 峰值使用量

    // 线程安全
    Mutex_t* mutex;          // 互斥锁
    bool thread_safe;        // 是否线程安全
} BufferPool_t;
```

### 2.3 缓冲池配置

```c
typedef struct BufferPoolConfig {
    char name[64];           // 池名称
    size_t buffer_size;      // 缓冲区大小
    size_t initial_buffers;  // 初始缓冲区数
    size_t max_buffers;      // 最大缓冲区数
    bool thread_safe;        // 是否线程安全
} BufferPoolConfig_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建缓冲池
BufferPool_t* buffer_pool_create(size_t buffer_size, size_t initial_buffers);

// 创建缓冲池（指定配置）
BufferPool_t* buffer_pool_create_with_config(
    const BufferPoolConfig_t* config);

// 销毁缓冲池
void buffer_pool_destroy(BufferPool_t* pool);
```

### 3.2 缓冲区操作

```c
// 获取缓冲区
Buffer_t* buffer_pool_acquire(BufferPool_t* pool);

// 获取缓冲区（指定最小大小）
Buffer_t* buffer_pool_acquire_min(BufferPool_t* pool, size_t min_size);

// 归还缓冲区
void buffer_pool_release(BufferPool_t* pool, Buffer_t* buffer);
```

### 3.3 缓冲区管理

```c
// 扩容缓冲池
int buffer_pool_expand(BufferPool_t* pool, size_t add_count);

// 缩容缓冲池
int buffer_pool_shrink(BufferPool_t* pool);

// 获取空闲缓冲区数
size_t buffer_pool_get_free_count(const BufferPool_t* pool);

// 获取已用缓冲区数
size_t buffer_pool_get_used_count(const BufferPool_t* pool);
```

### 3.4 统计信息

```c
// 获取缓冲池统计信息
typedef struct BufferPoolStats {
    char name[64];           // 池名称
    size_t buffer_size;      // 缓冲区大小
    size_t total_buffers;    // 总缓冲区数
    size_t used_buffers;     // 已用缓冲区数
    size_t free_buffers;     // 空闲缓冲区数
    uint64_t total_allocs;   // 总分配次数
    uint64_t total_frees;    // 总释放次数
    uint64_t peak_used;      // 峰值使用量
} BufferPoolStats_t;

BufferPoolStats_t buffer_pool_get_stats(const BufferPool_t* pool);
```

### 3.5 线程安全

```c
// 设置线程安全
void buffer_pool_set_thread_safe(BufferPool_t* pool, bool safe);

// 获取线程安全状态
bool buffer_pool_is_thread_safe(const BufferPool_t* pool);
```

## 4. 架构设计

### 4.1 BufferPool架构

```
┌─────────────────────────────────────────┐
│           BufferPool Module              │
├─────────────────────────────────────────┤
│  Pool Management                         │
│  - create/destroy                       │
│  - expand/shrink                        │
├─────────────────────────────────────────┤
│  Buffer Operations                       │
│  - acquire/release                       │
│  - acquire_min                          │
├─────────────────────────────────────────┤
│  Statistics                              │
│  - get stats                            │
│  - get_free/used count                 │
├─────────────────────────────────────────┤
│  Thread-Safety                          │
│  - set thread safe                      │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
Buffer Array   Mutex
(内存数组）     (互斥锁）
```

### 4.2 缓冲区分配流程

```
buffer_pool_acquire()
        │
        ├─> 检查空闲链表
        │     ├─> 有空闲块?
        │     │     ├─> Yes ──> 从空闲链表取出
        │     │     │            ├─> 标记为使用中
        │     │     │            └─> 返回
        │     │     │
        │     │     └─> No ──> 检查是否可以扩容
        │     │                   ├─> 可扩容?
        │     │                   │     ├─> Yes ──> 扩容
        │     │                   │     │        ├─> 分配新缓冲区
        │     │                   │     │        └─> 返回
        │     │                   │     └─> No ──> 返回NULL
        │     │                   │
        │     └───────────────────────┴────────> 返回NULL
        │
        └─> 返回Buffer_t* or NULL
```

### 4.3 缓冲区归还流程

```
buffer_pool_release(buffer)
        │
        ├─> 检查buffer是否在池中
        │     ├─> 不在池中 ──> 直接返回（或错误）
        │     └─> 在池中 ──> 继续
        │
        ├─> 标记为空闲
        │     ├─> buffer->in_use = false
        │     └─> buffer->used = 0
        │
        ├─> 添加到空闲链表
        │     ├─> buffer->next = pool->free_list
        │     └─> pool->free_list = buffer
        │
        └─> 返回
```

## 5. 实现细节

### 5.1 创建缓冲池

```c
BufferPool_t* buffer_pool_create(size_t buffer_size, size_t initial_buffers) {
    BufferPoolConfig_t config;
    config.name[0] = '\0';
    config.buffer_size = buffer_size;
    config.initial_buffers = initial_buffers;
    config.max_buffers = SIZE_MAX;
    config.thread_safe = false;

    return buffer_pool_create_with_config(&config);
}

BufferPool_t* buffer_pool_create_with_config(
    const BufferPoolConfig_t* config) {

    BufferPool_t* pool = malloc(sizeof(BufferPool_t));
    if (!pool) return NULL;

    memset(pool, 0, sizeof(BufferPool_t));

    // 初始化基本信息
    if (config->name[0] != '\0') {
        strncpy(pool->name, config->name, sizeof(pool->name));
    }

    pool->buffer_size = config->buffer_size;
    pool->initial_buffers = config->initial_buffers;
    pool->max_buffers = config->max_buffers;
    pool->current_buffers = 0;

    // 分配缓冲区数组
    pool->buffers = calloc(config->initial_buffers, sizeof(Buffer_t));
    if (!pool->buffers) {
        free(pool);
        return NULL;
    }

    // 初始化缓冲区
    for (size_t i = 0; i < config->initial_buffers; ++i) {
        Buffer_t* buffer = &pool->buffers[i];

        buffer->data = malloc(config->buffer_size);
        if (!buffer->data) {
            // 清理已分配的内存
            for (size_t j = 0; j < i; ++j) {
                free(pool->buffers[j].data);
            }
            free(pool->buffers);
            free(pool);
            return NULL;
        }

        buffer->size = config->buffer_size;
        buffer->used = 0;
        buffer->in_use = false;

        // 添加到空闲链表
        buffer->next = pool->free_list;
        pool->free_list = buffer;
    }

    pool->current_buffers = config->initial_buffers;
    pool->total_allocs = 0;
    pool->total_frees = 0;
    pool->peak_used = 0;

    // 创建互斥锁（如果需要）
    pool->thread_safe = config->thread_safe;
    if (pool->thread_safe) {
        pool->mutex = mutex_create();
        if (!pool->mutex) {
            // 清理已分配的内存
            for (size_t i = 0; i < pool->current_buffers; ++i) {
                free(pool->buffers[i].data);
            }
            free(pool->buffers);
            free(pool);
            return NULL;
        }
    } else {
        pool->mutex = NULL;
    }

    return pool;
}
```

### 5.2 获取缓冲区

```c
Buffer_t* buffer_pool_acquire(BufferPool_t* pool) {
    if (!pool) return NULL;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 检查空闲链表
    Buffer_t* buffer = pool->free_list;
    if (!buffer) {
        // 空闲链表为空，尝试扩容
        if (!buffer_pool_expand(pool, pool->initial_buffers / 2)) {
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return NULL;
        }

        buffer = pool->free_list;
        if (!buffer) {
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return NULL;
        }
    }

    // 从空闲链表移除
    pool->free_list = buffer->next;

    // 标记为使用中
    buffer->in_use = true;
    buffer->used = 0;

    pool->total_allocs++;

    // 更新峰值
    size_t used_count = pool->current_buffers - get_free_count(pool);
    if (used_count > pool->peak_used) {
        pool->peak_used = used_count;
    }

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }

    return buffer;
}
```

### 5.3 归还缓冲区

```c
void buffer_pool_release(BufferPool_t* pool, Buffer_t* buffer) {
    if (!pool || !buffer) return;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 检查buffer是否在池中
    if (buffer < pool->buffers ||
        buffer >= pool->buffers + pool->current_buffers) {
        // 不在池中
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return;
    }

    // 添加到空闲链表
    buffer->in_use = false;
    buffer->used = 0;
    buffer->next = pool->free_list;
    pool->free_list = buffer;

    pool->total_frees++;

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }
}
```

### 5.4 扩容缓冲池

```c
int buffer_pool_expand(BufferPool_t* pool, size_t add_count) {
    if (!pool || add_count == 0) return -1;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 检查是否超过最大值
    if (pool->current_buffers + add_count > pool->max_buffers) {
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return -1;
    }

    // 重新分配缓冲区数组
    Buffer_t* new_buffers = realloc(pool->buffers,
                                     (pool->current_buffers + add_count) *
                                     sizeof(Buffer_t));
    if (!new_buffers) {
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return -1;
    }

    pool->buffers = new_buffers;

    // 初始化新缓冲区
    for (size_t i = pool->current_buffers;
         i < pool->current_buffers + add_count; ++i) {
        Buffer_t* buffer = &pool->buffers[i];

        buffer->data = malloc(pool->buffer_size);
        if (!buffer->data) {
            // 清理新分配的缓冲区
            for (size_t j = pool->current_buffers; j < i; ++j) {
                free(pool->buffers[j].data);
            }
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return -1;
        }

        buffer->size = pool->buffer_size;
        buffer->used = 0;
        buffer->in_use = false;

        // 添加到空闲链表
        buffer->next = pool->free_list;
        pool->free_list = buffer;
    }

    pool->current_buffers += add_count;

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }

    return 0;
}
```

### 5.5 获取统计信息

```c
static size_t get_free_count(const BufferPool_t* pool) {
    size_t count = 0;
    Buffer_t* buffer = pool->free_list;

    while (buffer) {
        count++;
        buffer = buffer->next;
    }

    return count;
}

BufferPoolStats_t buffer_pool_get_stats(const BufferPool_t* pool) {
    BufferPoolStats_t stats;

    if (!pool) {
        memset(&stats, 0, sizeof(stats));
        return stats;
    }

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    strncpy(stats.name, pool->name, sizeof(stats.name));
    stats.buffer_size = pool->buffer_size;
    stats.total_buffers = pool->current_buffers;
    stats.used_buffers = pool->current_buffers - get_free_count(pool);
    stats.free_buffers = get_free_count(pool);
    stats.total_allocs = pool->total_allocs;
    stats.total_frees = pool->total_frees;
    stats.peak_used = pool->peak_used;

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }

    return stats;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "buffer_pool.h"

int main(void) {
    // 创建缓冲池（1KB缓冲区，初始100个）
    BufferPool_t* pool = buffer_pool_create(1024, 100);

    // 获取缓冲区
    Buffer_t* buf1 = buffer_pool_acquire(pool);
    Buffer_t* buf2 = buffer_pool_acquire(pool);

    // 使用缓冲区
    strcpy((char*)buf1->data, "Hello");
    strcpy((char*)buf2->data, "World");

    printf("%s %s\n", (char*)buf1->data, (char*)buf2->data);

    // 归还缓冲区
    buffer_pool_release(pool, buf1);
    buffer_pool_release(pool, buf2);

    // 获取统计
    BufferPoolStats_t stats = buffer_pool_get_stats(pool);
    printf("Total buffers: %zu\n", stats.total_buffers);
    printf("Total allocs: %lu\n", stats.total_allocs);

    // 销毁缓冲池
    buffer_pool_destroy(pool);

    return 0;
}
```

### 6.2 网络缓冲池

```c
// 创建网络接收缓冲池
BufferPool_t* network_pool = buffer_pool_create(65536, 100);  // 64KB缓冲区

void on_data_received(uint64_t conn_id, const void* data, size_t len) {
    // 获取缓冲区
    Buffer_t* buffer = buffer_pool_acquire(network_pool);
    if (!buffer) {
        LOG_ERROR("Failed to acquire buffer");
        return;
    }

    // 复制数据到缓冲区
    memcpy(buffer->data, data, len);
    buffer->used = len;

    // 处理数据
    process_data(conn_id, buffer);

    // 归还缓冲区
    buffer_pool_release(network_pool, buffer);
}
```

### 6.3 线程安全使用

```c
void* worker_thread(void* arg) {
    BufferPool_t* pool = (BufferPool_t*)arg;

    for (int i = 0; i < 1000; i++) {
        // 获取缓冲区
        Buffer_t* buffer = buffer_pool_acquire(pool);
        if (!buffer) continue;

        // 使用缓冲区
        memset(buffer->data, 0, buffer->size);

        // 归还缓冲区
        buffer_pool_release(pool, buffer);
    }

    return NULL;
}

int main(void) {
    // 创建线程安全的缓冲池
    BufferPoolConfig_t config;
    strcpy(config.name, "WorkerPool");
    config.buffer_size = 4096;
    config.initial_buffers = 100;
    config.max_buffers = 1000;
    config.thread_safe = true;

    BufferPool_t* pool = buffer_pool_create_with_config(&config);

    // 创建多个线程
    const int THREAD_COUNT = 10;
    Thread_t threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_create(&threads[i], worker_thread, pool);
    }

    // 等待完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(&threads[i]);
    }

    // 获取统计
    BufferPoolStats_t stats = buffer_pool_get_stats(pool);
    printf("Total allocs: %lu, Total frees: %lu\n",
           stats.total_allocs, stats.total_frees);

    buffer_pool_destroy(pool);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 空闲链表：O(1)获取和归还
- 固定大小：减少内存碎片
- 批量扩容：减少扩容次数
- 缓存友好：连续内存布局

### 7.2 性能考虑

- 获取复杂度：O(1)（最坏O(n)，需要扩容时）
- 归还复杂度：O(1)
- 内存开销：极低（仅Buffer_t结构体）
- 适用场景：网络I/O、临时缓冲区

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个池一个锁
- 可选配置：用户可选择是否线程安全

## 9. 测试策略

### 9.1 单元测试

```c
void test_buffer_pool_basic(void) {
    BufferPool_t* pool = buffer_pool_create(1024, 10);

    // 获取缓冲区
    Buffer_t* buf1 = buffer_pool_acquire(pool);
    assert(buf1 != NULL);
    assert(buf1->size == 1024);

    Buffer_t* buf2 = buffer_pool_acquire(pool);
    assert(buf2 != NULL);
    assert(buf2 != buf1);

    // 归还缓冲区
    buffer_pool_release(pool, buf1);
    buffer_pool_release(pool, buf2);

    // 验证复用
    Buffer_t* buf3 = buffer_pool_acquire(pool);
    assert(buf3 == buf1 || buf3 == buf2);

    buffer_pool_destroy(pool);
}
```

### 9.2 性能测试

```c
void test_buffer_pool_performance(void) {
    BufferPool_t* pool = buffer_pool_create(1024, 100);

    uint64_t start = platform_get_current_time_us();

    // 分配100万次
    for (int i = 0; i < 1000000; i++) {
        Buffer_t* buffer = buffer_pool_acquire(pool);
        buffer_pool_release(pool, buffer);
    }

    uint64_t elapsed = platform_get_current_time_us() - start;

    printf("Allocated/Released 1M buffers in %lu us (%.0f ops/sec)\n",
           elapsed, 2000000.0 / (elapsed / 1000000.0));

    buffer_pool_destroy(pool);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 自适应扩容：根据使用模式动态调整
- 多大小池：支持多个不同大小的缓冲池
- 预取机制：预取缓冲区提高性能
- 性能监控：更详细的性能统计

### 10.2 性能优化

- 无锁实现：原子操作实现无锁池
- 分段锁：按缓冲区分段加锁
- NUMA感知：NUMA架构优化
- 缓存优化：更优的缓存布局
