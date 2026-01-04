# MemoryPool 模块设计文档

## 1. 模块概述

**模块名称**：MemoryPool  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/memory_pool.h`, `src/stdlib/src/memory_pool.c`  
**职责**：提供多级内存池，高效管理不同大小的内存分配

### 1.1 设计目标

- 多级分配：支持小/中/大对象分配
- 高性能：快速分配和释放
- 零碎片：内存连续分配
- 线程安全：支持多线程并发分配
- 内存统计：跟踪内存使用情况

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 多级池 | 小/中/大对象池 |
| 自动扩容 | 池满时自动扩容 |
| 内存对齐 | 优化缓存命中率 |
| 统计信息 | 分配/释放次数统计 |
| 线程安全 | 可选的线程安全支持 |

## 2. 数据结构设计

### 2.1 内存块

```c
typedef struct MemoryBlock {
    MemoryBlock_t* next;   // 下一个块
    size_t size;          // 块大小
    size_t used;          // 已使用大小
    bool in_use;          // 是否使用中
    void* memory;          // 内存地址
} MemoryBlock_t;
```

### 2.2 内存池

```c
typedef struct MemoryPool {
    char* name;               // 池名称
    size_t block_size;       // 块大小
    size_t initial_blocks;    // 初始块数
    size_t max_blocks;        // 最大块数
    size_t current_blocks;    // 当前块数
    
    MemoryBlock_t* blocks;   // 块数组
    MemoryBlock_t* free_list; // 空闲链表
    size_t total_size;        // 总内存大小
    size_t used_size;         // 已使用大小
    
    // 统计信息
    uint64_t alloc_count;    // 分配次数
    uint64_t free_count;     // 释放次数
    uint64_t peak_used;      // 峰值使用量
    
    // 线程安全（可选）
    Mutex_t* mutex;
    bool thread_safe;
} MemoryPool_t;
```

### 2.3 多级内存池

```c
typedef struct MultiLevelMemoryPool {
    MemoryPool_t* small_pool;   // 小对象池（< 1KB）
    MemoryPool_t* medium_pool;  // 中对象池（1KB - 64KB）
    MemoryPool_t* large_pool;   // 大对象池（> 64KB）
    
    // 分配策略
    void (*allocate)(struct MultiLevelMemoryPool*, size_t size);
    void (*deallocate)(struct MultiLevelMemoryPool*, void* ptr);
} MultiLevelMemoryPool_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建内存池（指定块大小）
MemoryPool_t* memory_pool_create(size_t block_size, size_t initial_blocks);

// 创建内存池（指定配置）
MemoryPool_t* memory_pool_create_with_config(const MemoryPoolConfig_t* config);

// 创建多级内存池
MultiLevelMemoryPool_t* multi_level_pool_create(void);

// 销毁内存池
void memory_pool_destroy(MemoryPool_t* pool);
void multi_level_pool_destroy(MultiLevelMemoryPool_t* mpool);
```

### 3.2 内存分配

```c
// 从内存池分配（固定大小）
void* memory_pool_alloc(MemoryPool_t* pool);

// 从内存池分配（指定大小）
void* memory_pool_alloc_size(MemoryPool_t* pool, size_t size);

// 从多级池分配（自动选择级别）
void* multi_level_pool_alloc(MultiLevelMemoryPool_t* mpool, size_t size);

// 分配并清零
void* memory_pool_calloc(MemoryPool_t* pool);
void* memory_pool_calloc_size(MemoryPool_t* pool, size_t size);
```

### 3.3 内存释放

```c
// 释放内存到池
void memory_pool_free(MemoryPool_t* pool, void* ptr);

// 从多级池释放
void multi_level_pool_free(MultiLevelMemoryPool_t* mpool, void* ptr);

// 释放所有未使用块
void memory_pool_shrink(MemoryPool_t* pool);
```

### 3.4 查询接口

```c
// 获取池信息
typedef struct MemoryPoolInfo {
    char name[64];
    size_t block_size;
    size_t total_blocks;
    size_t used_blocks;
    size_t free_blocks;
    size_t total_size;
    size_t used_size;
    size_t free_size;
    uint64_t alloc_count;
    uint64_t free_count;
} MemoryPoolInfo_t;

MemoryPoolInfo_t memory_pool_get_info(const MemoryPool_t* pool);

// 获取多级池信息
typedef struct MultiLevelPoolInfo {
    MemoryPoolInfo_t small;
    MemoryPoolInfo_t medium;
    MemoryPoolInfo_t large;
    size_t total_size;
    size_t used_size;
} MultiLevelPoolInfo_t;

MultiLevelPoolInfo_t multi_level_pool_get_info(const MultiLevelMemoryPool_t* mpool);
```

### 3.5 重置接口

```c
// 重置内存池（保留块，清空使用标记）
void memory_pool_reset(MemoryPool_t* pool);

// 清空内存池（释放所有块）
void memory_pool_clear(MemoryPool_t* pool);

// 重置多级池
void multi_level_pool_reset(MultiLevelMemoryPool_t* mpool);
```

## 4. 架构设计

### 4.1 MemoryPool模块架构

```
┌─────────────────────────────────────────────────┐
│              MemoryPool Module                   │
├─────────────────────────────────────────────────┤
│  API Layer                                       │
│  - memory_pool_alloc()                        │
│  - memory_pool_free()                         │
│  - memory_pool_get_info()                      │
├─────────────────────────────────────────────────┤
│  Multi-Level Pool                               │
│  - Small Pool (< 1KB)                        │
│  - Medium Pool (1KB - 64KB)                   │
│  - Large Pool (> 64KB)                         │
├─────────────────────────────────────────────────┤
│  Block Management                               │
│  - Block Array                                │
│  - Free List (Linked List)                    │
│  - Block Allocation                            │
├─────────────────────────────────────────────────┤
│  Thread-Safety                                 │
│  - Mutex (Optional)                           │
│  - Atomic Operations                           │
└─────────────────────────────────────────────────┘
```

### 4.2 多级分配策略

```
Allocation Request
       │
       │ size < 1KB?
       ├─ Yes → Small Pool
       │
       │ size < 64KB?
       ├─ Yes → Medium Pool
       │
       └── No  → Large Pool
```

### 4.3 内存布局

```
MemoryBlock (16KB)
┌─────────────────────┐
│ Block Header (64B)  │
│ - next              │
│ - size              │
│ - used              │
│ - in_use            │
│ - memory            │
├─────────────────────┤
│                     │
│   User Data        │
│   (16KB - 64B)      │
│                     │
└─────────────────────┘
```

## 5. 实现细节

### 5.1 内存池创建

```c
MemoryPool_t* memory_pool_create(size_t block_size, size_t initial_blocks) {
    MemoryPool_t* pool = malloc(sizeof(MemoryPool_t));
    if (!pool) return NULL;
    
    memset(pool, 0, sizeof(MemoryPool_t));
    pool->block_size = block_size;
    pool->initial_blocks = initial_blocks;
    pool->max_blocks = UINT64_MAX;
    pool->current_blocks = 0;
    
    // 分配块数组
    pool->blocks = calloc(initial_blocks, sizeof(MemoryBlock_t));
    if (!pool->blocks) {
        free(pool);
        return NULL;
    }
    
    // 初始化块
    for (size_t i = 0; i < initial_blocks; ++i) {
        MemoryBlock_t* block = &pool->blocks[i];
        block->memory = malloc(block_size);
        if (!block->memory) {
            // 清理已分配的内存
            for (size_t j = 0; j < i; ++j) {
                free(pool->blocks[j].memory);
            }
            free(pool->blocks);
            free(pool);
            return NULL;
        }
        
        block->size = block_size;
        block->used = 0;
        block->in_use = false;
        
        // 添加到空闲链表
        block->next = pool->free_list;
        pool->free_list = block;
    }
    
    pool->current_blocks = initial_blocks;
    pool->total_size = block_size * initial_blocks;
    
    return pool;
}
```

### 5.2 内存分配

```c
void* memory_pool_alloc(MemoryPool_t* pool) {
    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }
    
    MemoryBlock_t* block = pool->free_list;
    if (!block) {
        // 空闲链表为空，尝试扩容
        if (!memory_pool_expand(pool)) {
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return NULL;
        }
        block = pool->free_list;
    }
    
    // 从空闲链表移除
    pool->free_list = block->next;
    
    // 标记为使用中
    block->in_use = true;
    block->used = 0;
    
    pool->used_size += block->size;
    pool->alloc_count++;
    
    if (pool->used_size > pool->peak_used) {
        pool->peak_used = pool->used_size;
    }
    
    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }
    
    return block->memory;
}
```

### 5.3 内存释放

```c
void memory_pool_free(MemoryPool_t* pool, void* ptr) {
    if (!ptr) return;
    
    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }
    
    // 查找对应的块
    MemoryBlock_t* block = NULL;
    for (size_t i = 0; i < pool->current_blocks; ++i) {
        if (pool->blocks[i].memory == ptr) {
            block = &pool->blocks[i];
            break;
        }
    }
    
    if (!block || !block->in_use) {
        // 无效指针或双重释放
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return;
    }
    
    // 添加到空闲链表
    block->next = pool->free_list;
    pool->free_list = block;
    block->in_use = false;
    block->used = 0;
    
    pool->used_size -= block->size;
    pool->free_count++;
    
    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }
}
```

### 5.4 多级池分配

```c
MultiLevelMemoryPool_t* multi_level_pool_create(void) {
    MultiLevelMemoryPool_t* mpool = malloc(sizeof(MultiLevelMemoryPool_t));
    if (!mpool) return NULL;
    
    // 创建三级池
    mpool->small_pool = memory_pool_create(1024, 100);      // 1KB * 100
    mpool->medium_pool = memory_pool_create(65536, 20);   // 64KB * 20
    mpool->large_pool = memory_pool_create(1048576, 5);  // 1MB * 5
    
    if (!mpool->small_pool || !mpool->medium_pool || !mpool->large_pool) {
        // 清理已分配的池
        if (mpool->small_pool) memory_pool_destroy(mpool->small_pool);
        if (mpool->medium_pool) memory_pool_destroy(mpool->medium_pool);
        if (mpool->large_pool) memory_pool_destroy(mpool->large_pool);
        free(mpool);
        return NULL;
    }
    
    return mpool;
}

void* multi_level_pool_alloc(MultiLevelMemoryPool_t* mpool, size_t size) {
    // 根据大小选择合适的池
    if (size < 1024) {
        return memory_pool_alloc(mpool->small_pool);
    } else if (size < 65536) {
        return memory_pool_alloc(mpool->medium_pool);
    } else {
        return memory_pool_alloc(mpool->large_pool);
    }
}
```

### 5.5 扩容操作

```c
int memory_pool_expand(MemoryPool_t* pool) {
    size_t new_blocks = pool->current_blocks / 2;  // 扩容50%
    if (new_blocks == 0) new_blocks = 1;
    
    size_t new_total = pool->current_blocks + new_blocks;
    if (new_total > pool->max_blocks) {
        return -1;  // 达到最大块数限制
    }
    
    // 重新分配块数组
    MemoryBlock_t* new_blocks = realloc(pool->blocks,
                                             new_total * sizeof(MemoryBlock_t));
    if (!new_blocks) {
        return -1;
    }
    
    pool->blocks = new_blocks;
    
    // 初始化新块
    for (size_t i = pool->current_blocks; i < new_total; ++i) {
        MemoryBlock_t* block = &pool->blocks[i];
        block->memory = malloc(pool->block_size);
        if (!block->memory) {
            // 清理新分配的块
            for (size_t j = pool->current_blocks; j < i; ++j) {
                free(pool->blocks[j].memory);
            }
            return -1;
        }
        
        block->size = pool->block_size;
        block->used = 0;
        block->in_use = false;
        
        // 添加到空闲链表
        block->next = pool->free_list;
        pool->free_list = block;
    }
    
    pool->current_blocks = new_total;
    pool->total_size = pool->block_size * new_total;
    
    return 0;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "memory_pool.h"

int main(void) {
    // 创建内存池（1KB块大小，初始100个块）
    MemoryPool_t* pool = memory_pool_create(1024, 100);
    
    // 分配内存
    void* ptr1 = memory_pool_alloc(pool);
    void* ptr2 = memory_pool_alloc(pool);
    
    strcpy((char*)ptr1, "Hello");
    strcpy((char*)ptr2, "World");
    
    printf("%s %s\n", (char*)ptr1, (char*)ptr2);
    
    // 释放内存
    memory_pool_free(pool, ptr1);
    memory_pool_free(pool, ptr2);
    
    // 获取池信息
    MemoryPoolInfo_t info = memory_pool_get_info(pool);
    printf("Total: %zu, Used: %zu, Free: %zu\n",
           info.total_size, info.used_size, info.free_size);
    
    // 销毁内存池
    memory_pool_destroy(pool);
    return 0;
}
```

### 6.2 多级池使用

```c
int main(void) {
    // 创建多级内存池
    MultiLevelMemoryPool_t* mpool = multi_level_pool_create();
    
    // 分配不同大小的对象
    void* small_obj = multi_level_pool_alloc(mpool, 512);     // 小对象
    void* medium_obj = multi_level_pool_alloc(mpool, 16384);  // 中对象（16KB）
    void* large_obj = multi_level_pool_alloc(mpool, 262144);  // 大对象（256KB）
    
    // 使用对象
    // ...
    
    // 释放对象
    multi_level_pool_free(mpool, small_obj);
    multi_level_pool_free(mpool, medium_obj);
    multi_level_pool_free(mpool, large_obj);
    
    // 获取多级池信息
    MultiLevelPoolInfo_t info = multi_level_pool_get_info(mpool);
    printf("Small Pool: %zu/%zu blocks used\n",
           info.small.used_blocks, info.small.total_blocks);
    printf("Medium Pool: %zu/%zu blocks used\n",
           info.medium.used_blocks, info.medium.total_blocks);
    printf("Large Pool: %zu/%zu blocks used\n",
           info.large.used_blocks, info.large.total_blocks);
    
    // 销毁
    multi_level_pool_destroy(mpool);
    return 0;
}
```

### 6.3 线程安全使用

```c
void* thread_worker(void* arg) {
    MemoryPool_t* pool = (MemoryPool_t*)arg;
    
    // 分配和释放内存
    for (int i = 0; i < 1000; ++i) {
        void* ptr = memory_pool_alloc(pool);
        
        // 使用内存
        memset(ptr, 0, 1024);
        
        // 释放内存
        memory_pool_free(pool, ptr);
    }
    
    return NULL;
}

int main(void) {
    // 创建线程安全的内存池
    MemoryPoolConfig_t config;
    config.block_size = 4096;
    config.initial_blocks = 100;
    config.thread_safe = true;
    
    MemoryPool_t* pool = memory_pool_create_with_config(&config);
    
    // 创建多个线程并发使用
    const int THREAD_COUNT = 10;
    Thread_t* threads[THREAD_COUNT];
    
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads[i] = thread_create(thread_worker, pool);
    }
    
    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(threads[i]);
    }
    
    // 获取统计信息
    MemoryPoolInfo_t info = memory_pool_get_info(pool);
    printf("Total allocs: %lu, Total frees: %lu\n",
           info.alloc_count, info.free_count);
    
    // 销毁
    memory_pool_destroy(pool);
    return 0;
}
```

### 6.4 内存监控

```c
void monitor_memory_pool(MemoryPool_t* pool) {
    while (1) {
        sleep(5);  // 每5秒
        
        MemoryPoolInfo_t info = memory_pool_get_info(pool);
        
        printf("Memory Pool Statistics:\n");
        printf("  Total: %zu MB\n", info.total_size / (1024 * 1024));
        printf("  Used: %zu MB (%.1f%%)\n", 
               info.used_size / (1024 * 1024),
               (double)info.used_size / info.total_size * 100.0);
        printf("  Free: %zu MB\n", info.free_size / (1024 * 1024));
        printf("  Blocks: %zu used / %zu free\n",
               info.used_blocks, info.free_blocks);
        printf("  Peak: %zu MB\n", info.peak_used / (1024 * 1024));
        printf("  Allocs: %lu, Frees: %lu\n",
               info.alloc_count, info.free_count);
    }
}
```

## 7. 性能优化

### 7.1 分配策略

- 空闲链表：O(1)分配
- 块大小固定：减少碎片
- 多级池：优化不同大小对象
- 缓存友好：内存连续分配

### 7.2 扩容策略

- 按需扩容：池满时才扩容
- 扩容50%：避免频繁扩容
- 最大限制：防止无限增长
- 可配置：用户可配置初始大小

### 7.3 内存对齐

- 块大小：16字节对齐（缓存行大小）
- 内存对齐：使用posix_memalign或_aligned_alloc
- 优化缓存：提高缓存命中率

### 7.4 统计优化

- 原子操作：统计计数使用原子操作
- 延迟更新：批量更新统计信息
- 按需计算：get_info时才计算

## 8. 线程安全

### 8.1 并发模型

```
Thread 1                Thread 2                Thread N
   │                       │                       │
   │ alloc()               │                       │
   │ ──────────────>       │                       │
   │   lock mutex          │                       │
   │                       │                       │
   │   pop free list      │                       │
   │                       │                       │
   │   mark in_use        │                       │
   │                       │                       │
   │   unlock mutex        │                       │
   │ <──────────────       │                       │
   │                       │ alloc()               │
```

### 8.2 锁策略

- 粗粒度锁：整个池一个锁
- 可选配置：用户可选择是否线程安全
- 读写锁：读多写少场景（可选）
- 无锁池：使用CAS操作（高级）

## 9. 测试策略

### 9.1 单元测试

```c
void test_memory_pool_basic(void) {
    MemoryPool_t* pool = memory_pool_create(1024, 10);
    
    void* ptr1 = memory_pool_alloc(pool);
    void* ptr2 = memory_pool_alloc(pool);
    
    assert(ptr1 != NULL);
    assert(ptr2 != NULL);
    assert(ptr1 != ptr2);
    
    memory_pool_free(pool, ptr1);
    memory_pool_free(pool, ptr2);
    
    memory_pool_destroy(pool);
}

void test_memory_pool_expand(void) {
    MemoryPool_t* pool = memory_pool_create(1024, 2);
    
    // 分配超过初始数量的块
    void* ptrs[10];
    for (int i = 0; i < 10; ++i) {
        ptrs[i] = memory_pool_alloc(pool);
        assert(ptrs[i] != NULL);
    }
    
    // 释放所有块
    for (int i = 0; i < 10; ++i) {
        memory_pool_free(pool, ptrs[i]);
    }
    
    memory_pool_destroy(pool);
}
```

### 9.2 性能测试

```c
void test_memory_pool_throughput(void) {
    MemoryPool_t* pool = memory_pool_create(4096, 100);
    
    uint64_t start = platform_get_current_time_us();
    
    // 分配100万个块
    void** ptrs = malloc(sizeof(void*) * 1000000);
    for (int i = 0; i < 1000000; ++i) {
        ptrs[i] = memory_pool_alloc(pool);
    }
    
    uint64_t alloc_time = platform_get_current_time_us() - start;
    
    start = platform_get_current_time_us();
    
    // 释放所有块
    for (int i = 0; i < 1000000; ++i) {
        memory_pool_free(pool, ptrs[i]);
    }
    
    uint64_t free_time = platform_get_current_time_us() - start;
    
    printf("Memory Pool Performance:\n");
    printf("  Alloc 1M items: %lu us (%.0f ops/sec)\n",
           alloc_time, 1000000.0 / (alloc_time / 1000000.0));
    printf("  Free 1M items: %lu us (%.0f ops/sec)\n",
           free_time, 1000000.0 / (free_time / 1000000.0));
    
    free(ptrs);
    memory_pool_destroy(pool);
}
```

### 9.3 并发测试

```c
void test_memory_pool_concurrent(void) {
    MemoryPoolConfig_t config;
    config.block_size = 4096;
    config.initial_blocks = 100;
    config.thread_safe = true;
    
    MemoryPool_t* pool = memory_pool_create_with_config(&config);
    
    const int THREAD_COUNT = 20;
    const int ALLOCATIONS_PER_THREAD = 10000;
    
    uint64_t total_allocs = 0;
    Thread_t* threads[THREAD_COUNT];
    
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads[i] = thread_create(worker_thread, pool);
    }
    
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(threads[i]);
    }
    
    MemoryPoolInfo_t info = memory_pool_get_info(pool);
    assert(info.alloc_count == THREAD_COUNT * ALLOCATIONS_PER_THREAD);
    assert(info.free_count == THREAD_COUNT * ALLOCATIONS_PER_THREAD);
    
    memory_pool_destroy(pool);
}
```

## 10. 未来扩展

### 10.1 计划功能

- Arena分配器：批量分配/释放
- 对象池：泛型对象池
- 缓冲池：固定大小缓冲复用
- 垃圾回收：引用计数GC

### 10.2 性能优化

- NUMA感知：NUMA节点亲和性
- 内存预取：预取下一个块
- 批量操作：批量分配/释放
- 无锁池：完全无锁实现
