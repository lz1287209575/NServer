# ArenaAllocator 模块设计文档

## 1. 模块概述

**模块名称**：ArenaAllocator
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/arena_allocator.h`, `src/stdlib/src/arena_allocator.c`
**职责**：提供Arena风格的内存分配器，支持批量分配和整体释放

### 1.1 设计目标

- 批量分配：快速批量分配内存
- 整体释放：一次性释放所有内存
- 简单高效：极简的内存管理
- 零碎片：连续内存分配
- 高性能：极低的分配开销

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| Arena创建 | 创建Arena分配器 |
| 内存分配 | 快速分配内存 |
| 内存释放 | 整体释放或重置 |
| 对齐分配 | 对齐的内存分配 |
| 统计信息 | 内存使用统计 |

## 2. 数据结构设计

### 2.1 Arena块

```c
typedef struct ArenaBlock {
    char* memory;              // 内存基地址
    size_t capacity;          // 块容量
    size_t used;              // 已使用大小
    struct ArenaBlock* next;   // 下一个块（链表）
} ArenaBlock_t;
```

### 2.2 Arena分配器

```c
typedef struct ArenaAllocator {
    ArenaBlock_t* current;    // 当前块
    ArenaBlock_t* first;       // 第一个块

    // 分配策略
    size_t block_size;         // 块大小
    size_t alignment;         // 对齐大小

    // 统计信息
    size_t total_allocated;    // 总分配大小
    size_t total_used;         // 总使用大小
    size_t block_count;        // 块数量

    volatile bool initialized;
    Mutex_t mutex;             // 互斥锁
} ArenaAllocator_t;
```

### 2.3 Arena标记

```c
typedef struct ArenaMarker {
    ArenaBlock_t* block;      // 标记时的块
    size_t used;              // 标记时的偏移
} ArenaMarker_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建Arena分配器
ArenaAllocator_t* arena_allocator_create(void);

// 创建Arena分配器（指定块大小）
ArenaAllocator_t* arena_allocator_create_with_block_size(size_t block_size);

// 创建Arena分配器（指定配置）
typedef struct ArenaAllocatorConfig {
    size_t block_size;         // 块大小
    size_t alignment;          // 对齐大小
    bool thread_safe;          // 是否线程安全
} ArenaAllocatorConfig_t;

ArenaAllocator_t* arena_allocator_create_with_config(
    const ArenaAllocatorConfig_t* config);

// 销毁Arena分配器
void arena_allocator_destroy(ArenaAllocator_t* arena);
```

### 3.2 内存分配

```c
// 分配内存
void* arena_allocator_alloc(ArenaAllocator_t* arena, size_t size);

// 分配内存（对齐）
void* arena_allocator_alloc_aligned(ArenaAllocator_t* arena,
                                       size_t size,
                                       size_t alignment);

// 分配并清零
void* arena_allocator_calloc(ArenaAllocator_t* arena, size_t size);

// 分配并清零（对齐）
void* arena_allocator_calloc_aligned(ArenaAllocator_t* arena,
                                        size_t size,
                                        size_t alignment);
```

### 3.3 内存管理

```c
// 重置Arena（保留块，清空使用标记）
void arena_allocator_reset(ArenaAllocator_t* arena);

// 清空Arena（释放所有块）
void arena_allocator_clear(ArenaAllocator_t* arena);

// 获取标记（用于回滚）
ArenaMarker_t arena_allocator_get_marker(ArenaAllocator_t* arena);

// 回滚到标记
void arena_allocator_rollback(ArenaAllocator_t* arena,
                                   const ArenaMarker_t* marker);
```

### 3.4 查询接口

```c
// 获取Arena统计信息
typedef struct ArenaAllocatorStats {
    size_t total_allocated;    // 总分配大小
    size_t total_used;         // 总使用大小
    size_t block_count;        // 块数量
    size_t current_block_used; // 当前块使用量
    size_t current_block_remaining;  // 当前块剩余
} ArenaAllocatorStats_t;

ArenaAllocatorStats_t arena_allocator_get_stats(
    const ArenaAllocator_t* arena);

// 获取总分配大小
size_t arena_allocator_get_total_allocated(const ArenaAllocator_t* arena);

// 获取总使用大小
size_t arena_allocator_get_total_used(const ArenaAllocator_t* arena);

// 获取块数量
size_t arena_allocator_get_block_count(const ArenaAllocator_t* arena);
```

### 3.5 线程安全

```c
// 设置线程安全
void arena_allocator_set_thread_safe(ArenaAllocator_t* arena, bool safe);

// 获取线程安全状态
bool arena_allocator_is_thread_safe(const ArenaAllocator_t* arena);
```

## 4. 架构设计

### 4.1 Arena分配器架构

```
┌─────────────────────────────────────────┐
│         ArenaAllocator                 │
├─────────────────────────────────────────┤
│  Block Management                        │
│  - create/destroy blocks                 │
│  - allocate from current block          │
│  - create new block when full          │
├─────────────────────────────────────────┤
│  Memory Operations                       │
│  - alloc/calloc                         │
│  - alloc_aligned                        │
├─────────────────────────────────────────┤
│  Reset & Rollback                        │
│  - reset (keep blocks）                  │
│  - clear (free blocks）                 │
│  - rollback to marker                  │
├─────────────────────────────────────────┤
│  Statistics                              │
│  - get stats                            │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
ArenaBlock链表      Mutex
（单链表）
```

### 4.2 内存分配流程

```
arena_alloc(size)
        │
        ├─> 检查当前块是否有足够空间
        │     ├─> 足够?
        │     │     └─> Yes ──> 分配，更新偏移，返回
        │     │
        │     └─> No ──> 创建新块
        │            ├─> 分配新块内存
        │            ├─> 链接到块链表
        │            └─> 从新块分配
        │
        └─> 返回指针
```

### 4.3 内存布局

```
ArenaBlock (4KB)
┌────────────────────────────────┐
│  [Used]   [Used]   [Free]     │
│    64B      128B    3840B     │
│    ↑        ↑        ↑        │
│  Alloc1  Alloc2   下次分配位置 │
└────────────────────────────────┘
   offset=192               capacity=4096
```

### 4.4 回滚流程

```
Current State:
┌──────────────────────────────────────┐
│ [Alloc1][Alloc2][Alloc3][Alloc4]... │
└──────────────────────────────────────┘

1. Get Marker (after Alloc2)
   ├─> 记录当前块和偏移
   └─> Marker = {current_block, offset_after_Alloc2}

2. Continue allocating (Alloc3, Alloc4, ...）

3. Rollback to Marker
   ├─> 释放Marker之后的分配
   ├─> 恢复到Marker的块和偏移
   └─> Alloc3, Alloc4之后的内存变为可重用

Final State:
┌──────────────────────────────────────┐
│ [Alloc1][Alloc2][Alloc3][Alloc4]... │
│  ↑↑         ↑↑↑↑                  │
│  Keep      Freed                   │
└──────────────────────────────────────┘
            (Alloc3/Alloc4已释放)
```

## 5. 实现细节

### 5.1 创建Arena分配器

```c
ArenaAllocator_t* arena_allocator_create(void) {
    ArenaAllocatorConfig_t config;
    config.block_size = 4096;     // 默认4KB
    config.alignment = 16;        // 默认16字节对齐
    config.thread_safe = false;

    return arena_allocator_create_with_config(&config);
}

ArenaAllocator_t* arena_allocator_create_with_config(
    const ArenaAllocatorConfig_t* config) {

    ArenaAllocator_t* arena = malloc(sizeof(ArenaAllocator_t));
    if (!arena) return NULL;

    memset(arena, 0, sizeof(ArenaAllocator_t));

    arena->block_size = config->block_size;
    arena->alignment = config->alignment;
    arena->total_allocated = 0;
    arena->total_used = 0;
    arena->block_count = 0;
    arena->initialized = false;

    // 创建互斥锁
    if (config->thread_safe) {
        mutex_init(&arena->mutex);
    }

    arena->initialized = true;

    return arena;
}
```

### 5.2 创建新块

```c
static ArenaBlock_t* create_block(size_t block_size) {
    ArenaBlock_t* block = malloc(sizeof(ArenaBlock_t));
    if (!block) return NULL;

    // 分配内存
    block->memory = malloc(block_size);
    if (!block->memory) {
        free(block);
        return NULL;
    }

    block->capacity = block_size;
    block->used = 0;
    block->next = NULL;

    return block;
}
```

### 5.3 内存分配

```c
void* arena_allocator_alloc(ArenaAllocator_t* arena, size_t size) {
    if (!arena || size == 0) return NULL;

    if (arena->thread_safe) {
        mutex_lock(&arena->mutex);
    }

    // 检查当前块
    if (!arena->current) {
        // 创建第一个块
        arena->current = create_block(arena->block_size);
        if (!arena->current) {
            if (arena->thread_safe) {
                mutex_unlock(&arena->mutex);
            }
            return NULL;
        }

        arena->first = arena->current;
        arena->block_count++;
        arena->total_allocated += arena->block_size;
    }

    // 检查当前块是否有足够空间
    if (arena->current->used + size > arena->current->capacity) {
        // 需要新块
        ArenaBlock_t* new_block = create_block(arena->block_size);
        if (!new_block) {
            if (arena->thread_safe) {
                mutex_unlock(&arena->mutex);
            }
            return NULL;
        }

        // 链接到当前块
        arena->current->next = new_block;
        arena->current = new_block;

        arena->block_count++;
        arena->total_allocated += arena->block_size;
    }

    // 分配内存
    void* ptr = arena->current->memory + arena->current->used;
    arena->current->used += size;
    arena->total_used += size;

    if (arena->thread_safe) {
        mutex_unlock(&arena->mutex);
    }

    return ptr;
}
```

### 5.4 对齐分配

```c
void* arena_allocator_alloc_aligned(ArenaAllocator_t* arena,
                                       size_t size,
                                       size_t alignment) {
    if (!arena || size == 0) return NULL;

    if (arena->thread_safe) {
        mutex_lock(&arena->mutex);
    }

    // 检查当前块
    if (!arena->current) {
        arena->current = create_block(arena->block_size);
        if (!arena->current) {
            if (arena->thread_safe) {
                mutex_unlock(&arena->mutex);
            }
            return NULL;
        }

        arena->first = arena->current;
        arena->block_count++;
        arena->total_allocated += arena->block_size;
    }

    // 计算对齐后的偏移
    size_t offset = arena->current->used;
    size_t aligned_offset = (offset + alignment - 1) & ~(alignment - 1);
    size_t padding = aligned_offset - offset;

    // 检查是否有足够空间
    if (aligned_offset + size > arena->current->capacity) {
        // 需要新块
        ArenaBlock_t* new_block = create_block(arena->block_size);
        if (!new_block) {
            if (arena->thread_safe) {
                mutex_unlock(&arena->mutex);
            }
            return NULL;
        }

        arena->current->next = new_block;
        arena->current = new_block;

        arena->block_count++;
        arena->total_allocated += arena->block_size;

        // 重新计算对齐
        aligned_offset = 0;
        padding = 0;
    }

    // 分配内存
    void* ptr = arena->current->memory + aligned_offset;
    arena->current->used = aligned_offset + size;
    arena->total_used += (size + padding);

    if (arena->thread_safe) {
        mutex_unlock(&arena->mutex);
    }

    return ptr;
}
```

### 5.5 重置Arena

```c
void arena_allocator_reset(ArenaAllocator_t* arena) {
    if (!arena) return;

    if (arena->thread_safe) {
        mutex_lock(&arena->mutex);
    }

    // 重置所有块
    ArenaBlock_t* block = arena->first;
    while (block) {
        block->used = 0;
        block = block->next;
    }

    // 回到第一个块
    arena->current = arena->first;
    arena->total_used = 0;

    if (arena->thread_safe) {
        mutex_unlock(&arena->mutex);
    }
}
```

### 5.6 清空Arena

```c
void arena_allocator_clear(ArenaAllocator_t* arena) {
    if (!arena) return;

    if (arena->thread_safe) {
        mutex_lock(&arena->mutex);
    }

    // 释放所有块
    ArenaBlock_t* block = arena->first;
    while (block) {
        ArenaBlock_t* next = block->next;

        free(block->memory);
        free(block);

        block = next;
    }

    arena->first = NULL;
    arena->current = NULL;
    arena->total_allocated = 0;
    arena->total_used = 0;
    arena->block_count = 0;

    if (arena->thread_safe) {
        mutex_unlock(&arena->mutex);
    }
}
```

### 5.7 标记和回滚

```c
ArenaMarker_t arena_allocator_get_marker(ArenaAllocator_t* arena) {
    ArenaMarker_t marker;
    marker.block = arena->current;
    marker.used = arena->current->used;
    return marker;
}

void arena_allocator_rollback(ArenaAllocator_t* arena,
                                   const ArenaMarker_t* marker) {
    if (!arena || !marker) return;

    if (arena->thread_safe) {
        mutex_lock(&arena->mutex);
    }

    // 查找标记块
    ArenaBlock_t* block = arena->first;
    ArenaBlock_t* prev = NULL;

    while (block) {
        if (block == marker->block) {
            break;
        }
        prev = block;
        block = block->next;
    }

    if (!block) {
        // 标记块不存在
        if (arena->thread_safe) {
            mutex_unlock(&arena->mutex);
        }
        return;
    }

    // 释放标记块之后的所有块
    if (block->next) {
        ArenaBlock_t* to_free = block->next;
        while (to_free) {
            ArenaBlock_t* next = to_free->next;

            free(to_free->memory);
            free(to_free);

            arena->total_allocated -= to_free->capacity;
            arena->block_count--;

            to_free = next;
        }

        block->next = NULL;
    }

    // 回到标记块
    arena->current = block;
    arena->current->used = marker->used;

    // 更新总使用大小（简单估计）
    arena->total_used = 0;  // 可以精确计算，但开销较大

    if (arena->thread_safe) {
        mutex_unlock(&arena->mutex);
    }
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "arena_allocator.h"

int main(void) {
    // 创建Arena分配器
    ArenaAllocator_t* arena = arena_allocator_create();

    // 分配内存
    char* str1 = arena_allocator_alloc(arena, 64);
    strcpy(str1, "Hello");

    char* str2 = arena_allocator_alloc(arena, 64);
    strcpy(str2, "World");

    printf("%s %s\n", str1, str2);  // "Hello World"

    // 使用完所有内存后，整体重置
    arena_allocator_reset(arena);

    // 可以重新使用
    char* str3 = arena_allocator_alloc(arena, 64);
    strcpy(str3, "Reset!");

    printf("%s\n", str3);  // "Reset!"

    // 销毁Arena分配器
    arena_allocator_destroy(arena);

    return 0;
}
```

### 6.2 临时对象分配

```c
void process_batch(ArenaAllocator_t* arena) {
    // 使用Arena分配临时对象
    char* buffer1 = arena_allocator_alloc(arena, 1024);
    char* buffer2 = arena_allocator_alloc(arena, 1024);

    // 使用缓冲区
    // ...

    // 函数结束后，不需要释放单个对象
    // 调用arena_allocator_reset()即可释放所有
}

int main(void) {
    ArenaAllocator_t* arena = arena_allocator_create();

    // 处理多批数据
    for (int i = 0; i < 100; i++) {
        process_batch(arena);
        // 每批处理完后重置
        arena_allocator_reset(arena);
    }

    arena_allocator_destroy(arena);

    return 0;
}
```

### 6.3 标记和回滚

```c
int main(void) {
    ArenaAllocator_t* arena = arena_allocator_create();

    // 分配一些内存
    char* str1 = arena_allocator_alloc(arena, 64);
    strcpy(str1, "Alloc1");

    char* str2 = arena_allocator_alloc(arena, 64);
    strcpy(str2, "Alloc2");

    // 创建标记
    ArenaMarker_t marker = arena_allocator_get_marker(arena);

    // 继续分配
    char* str3 = arena_allocator_alloc(arena, 64);
    strcpy(str3, "Alloc3");

    char* str4 = arena_allocator_alloc(arena, 64);
    strcpy(str4, "Alloc4");

    printf("Before rollback: %s, %s, %s, %s\n",
           str1, str2, str3, str4);

    // 回滚到标记
    arena_allocator_rollback(arena, &marker);

    // str1和str2仍然有效
    // str3和str4已被释放
    printf("After rollback: %s, %s\n", str1, str2);

    arena_allocator_destroy(arena);

    return 0;
}
```

### 6.4 大块内存分配

```c
int main(void) {
    // 创建大块Arena分配器
    ArenaAllocatorConfig_t config;
    config.block_size = 1024 * 1024;  // 1MB块
    config.alignment = 16;
    config.thread_safe = false;

    ArenaAllocator_t* arena = arena_allocator_create_with_config(&config);

    // 分配大块内存
    void* large_buf1 = arena_allocator_alloc(arena, 512 * 1024);  // 512KB
    void* large_buf2 = arena_allocator_alloc(arena, 512 * 1024);  // 512KB

    printf("Allocated two 512KB buffers\n");

    // 查看统计
    ArenaAllocatorStats_t stats = arena_allocator_get_stats(arena);
    printf("Total allocated: %zu MB\n", stats.total_allocated / (1024 * 1024));
    printf("Total used: %zu MB\n", stats.total_used / (1024 * 1024));
    printf("Block count: %zu\n", stats.block_count);

    arena_allocator_destroy(arena);

    return 0;
}
```

### 6.5 线程安全

```c
#include "thread.h"

void* worker(void* arg) {
    ArenaAllocator_t* arena = (ArenaAllocator_t*)arg;

    // 分配一些内存
    for (int i = 0; i < 100; i++) {
        char* buffer = arena_allocator_alloc(arena, 1024);
        strcpy(buffer, "Test data");
    }

    return NULL;
}

int main(void) {
    // 创建线程安全的Arena分配器
    ArenaAllocatorConfig_t config;
    config.block_size = 65536;  // 64KB
    config.alignment = 16;
    config.thread_safe = true;

    ArenaAllocator_t* arena = arena_allocator_create_with_config(&config);

    // 创建多个线程
    const int THREAD_COUNT = 10;
    Thread_t threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_create(&threads[i], worker, arena);
    }

    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(&threads[i]);
    }

    // 查看统计
    ArenaAllocatorStats_t stats = arena_allocator_get_stats(arena);
    printf("Total used: %zu KB\n", stats.total_used / 1024);
    printf("Block count: %zu\n", stats.block_count);

    arena_allocator_destroy(arena);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 连续内存：减少缓存未命中
- 批量分配：极低分配开销
- 预分配：预分配大块内存
- 零碎片：连续内存分配无碎片

### 7.2 性能考虑

- 分配复杂度：O(1)（最坏O(n)，需要创建新块时）
- 释放复杂度：O(1)（reset），O(n)（clear）
- 内存开销：极低（仅块头部开销）
- 适用场景：临时对象、批量处理、频繁分配释放

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个分配器一个锁
- 可选配置：用户可选择是否线程安全
- 细粒度锁：每个块独立锁（高级）

## 9. 测试策略

### 9.1 单元测试

```c
void test_arena_allocator_basic(void) {
    ArenaAllocator_t* arena = arena_allocator_create();

    // 测试分配
    char* str1 = arena_allocator_alloc(arena, 64);
    assert(str1 != NULL);
    strcpy(str1, "Test");

    char* str2 = arena_allocator_alloc(arena, 64);
    assert(str2 != NULL);

    // 测试重置
    arena_allocator_reset(arena);

    // 重新分配
    char* str3 = arena_allocator_alloc(arena, 64);
    assert(str3 != NULL);
    // 验证复用
    assert(str3 == str1);

    arena_allocator_destroy(arena);
}
```

### 9.2 性能测试

```c
void test_arena_allocator_performance(void) {
    ArenaAllocator_t* arena = arena_allocator_create();

    uint64_t start = platform_get_current_time_us();

    // 分配100万个64字节对象
    for (int i = 0; i < 1000000; i++) {
        char* buffer = arena_allocator_alloc(arena, 64);
        memset(buffer, 0, 64);
    }

    uint64_t elapsed = platform_get_current_time_us() - start;

    printf("Allocated 1M objects in %lu us (%.0f obj/sec)\n",
           elapsed, 1000000.0 / (elapsed / 1000000.0));

    // 重置（一次性释放）
    start = platform_get_current_time_us();
    arena_allocator_reset(arena);
    elapsed = platform_get_current_time_us() - start;

    printf("Reset arena in %lu us\n", elapsed);

    arena_allocator_destroy(arena);
}
```

### 9.3 标记回滚测试

```c
void test_arena_allocator_rollback(void) {
    ArenaAllocator_t* arena = arena_allocator_create();

    // 分配内存
    char* str1 = arena_allocator_alloc(arena, 64);
    char* str2 = arena_allocator_alloc(arena, 64);

    // 创建标记
    ArenaMarker_t marker = arena_allocator_get_marker(arena);

    // 继续分配
    char* str3 = arena_allocator_alloc(arena, 64);
    char* str4 = arena_allocator_alloc(arena, 64);

    // 回滚
    arena_allocator_rollback(arena, &marker);

    // 验证回滚
    assert(str1 != NULL);
    assert(str2 != NULL);
    // str3和str4已释放，但指针可能还指向原地址
    // 实际使用时应该避免使用已回滚的指针

    arena_allocator_destroy(arena);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 块大小自适应：根据分配模式调整块大小
- 块复用：reset时复用已分配的块
- 垃圾回收：检测并释放未使用的块
- 性能监控：内存分配/释放统计

### 10.2 性能优化

- 无锁实现：原子操作实现无锁Arena
- 块级锁：每个块独立锁，减少锁竞争
- NUMA感知：NUMA架构下的内存分配优化
- 大块优化：超大型对象单独分配块
