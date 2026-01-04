# MemoryAllocator 模块设计文档

## 1. 模块概述

**模块名称**：MemoryAllocator  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/memory_allocator.h`, `src/stdlib/src/memory_allocator.c`  
**职责**：提供自定义内存分配器接口和实现

### 1.1 设计目标

- 接口抽象：统一的内存分配接口
- 可扩展：支持多种分配策略
- 高性能：优于系统malloc
- 可观测：支持内存统计和调试

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 分配/释放 | 统一的malloc/free接口 |
| 重新分配 | 类似realloc的接口 |
| 对齐分配 | 支持对齐分配 |
| 统计信息 | 分配次数、内存使用量 |
| 调试模式 | 检测内存泄漏、越界访问 |

## 2. 数据结构设计

### 2.1 MemoryAllocator接口

```c
typedef struct MemoryAllocator {
    void* (*alloc)(struct MemoryAllocator* allocator, uint64_t size);
    void (*free)(struct MemoryAllocator* allocator, void* ptr);
    void* (*realloc)(struct MemoryAllocator* allocator, void* ptr, uint64_t new_size);
    void* (*alloc_aligned)(struct MemoryAllocator* allocator, uint64_t size, uint64_t alignment);
    void (*destroy)(struct MemoryAllocator* allocator);
    void* user_data;
} MemoryAllocator_t;
```

### 2.2 统计信息

```c
typedef struct AllocatorStats {
    uint64_t total_allocations;      // 总分配次数
    uint64_t total_deallocations;    // 总释放次数
    uint64_t current_bytes;          // 当前使用字节数
    uint64_t peak_bytes;             // 峰值字节数
    uint64_t total_bytes_allocated;   // 累计分配字节数
    uint64_t total_bytes_freed;      // 累计释放字节数
} AllocatorStats_t;
```

### 2.3 分配器类型

```c
typedef enum AllocatorType {
    ALLOCATOR_TYPE_SYSTEM,       // 系统分配器（直接调用malloc）
    ALLOCATOR_TYPE_ARENA,       // Arena分配器
    ALLOCATOR_TYPE_POOL,         // 内存池分配器
    ALLOCATOR_TYPE_LINEAR,       // 线性分配器
    ALLOCATOR_TYPE_STACK,        // 栈分配器
    ALLOCATOR_TYPE_CUSTOM        // 自定义分配器
} AllocatorType_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建系统分配器（默认）
MemoryAllocator_t* memory_allocator_system_create(void);

// 创建Arena分配器
MemoryAllocator_t* memory_allocator_arena_create(uint64_t initial_size);

// 创建内存池分配器
MemoryAllocator_t* memory_allocator_pool_create(uint64_t block_size, uint64_t block_count);

// 创建线性分配器
MemoryAllocator_t* memory_allocator_linear_create(uint64_t capacity);

// 创建栈分配器
MemoryAllocator_t* memory_allocator_stack_create(uint64_t capacity);

// 销毁分配器
void memory_allocator_destroy(MemoryAllocator_t* allocator);
```

### 3.2 分配/释放

```c
// 分配内存
void* memory_allocator_alloc(MemoryAllocator_t* allocator, uint64_t size);

// 释放内存
void memory_allocator_free(MemoryAllocator_t* allocator, void* ptr);

// 重新分配内存
void* memory_allocator_realloc(MemoryAllocator_t* allocator, void* ptr, uint64_t new_size);

// 对齐分配
void* memory_allocator_alloc_aligned(MemoryAllocator_t* allocator, uint64_t size, uint64_t alignment);

// 分配并清零
void* memory_allocator_calloc(MemoryAllocator_t* allocator, uint64_t count, uint64_t size);
```

### 3.3 统计信息

```c
// 获取统计信息
AllocatorStats_t memory_allocator_get_stats(const MemoryAllocator_t* allocator);

// 重置统计信息
void memory_allocator_reset_stats(MemoryAllocator_t* allocator);

// 打印统计信息
void memory_allocator_print_stats(const MemoryAllocator_t* allocator);

// 获取分配器类型
AllocatorType_t memory_allocator_get_type(const MemoryAllocator_t* allocator);
```

### 3.4 调试功能

```c
// 启用调试模式
void memory_allocator_enable_debug(MemoryAllocator_t* allocator);

// 禁用调试模式
void memory_allocator_disable_debug(MemoryAllocator_t* allocator);

// 检查内存泄漏
bool memory_allocator_check_leaks(const MemoryAllocator_t* allocator);

// 标记内存（用于检测未初始化内存）
void memory_allocator_mark_memory(void* ptr, uint8_t value);

// 检查内存标记
bool memory_allocator_check_memory(const void* ptr, uint8_t value);
```

### 3.5 Arena分配器专用

```c
// 重置Arena（释放所有分配）
void memory_allocator_arena_reset(MemoryAllocator_t* allocator);

// 获取Arena当前偏移
uint64_t memory_allocator_arena_get_offset(const MemoryAllocator_t* allocator);
```

### 3.6 线性分配器专用

```c
// 重置线性分配器
void memory_allocator_linear_reset(MemoryAllocator_t* allocator);

// 获取当前偏移
uint64_t memory_allocator_linear_get_offset(const MemoryAllocator_t* allocator);

// 标记当前位置
uint64_t memory_allocator_linear_mark(MemoryAllocator_t* allocator);

// 回退到标记位置
void memory_allocator_linear_reset_to_mark(MemoryAllocator_t* allocator, uint64_t mark);
```

### 3.7 栈分配器专用

```c
// 入栈
void memory_allocator_stack_push(MemoryAllocator_t* allocator, uint64_t size);

// 出栈
void memory_allocator_stack_pop(MemoryAllocator_t* allocator);

// 获取栈深度
uint64_t memory_allocator_stack_depth(const MemoryAllocator_t* allocator);
```

### 3.8 自定义分配器

```c
// 创建自定义分配器
MemoryAllocator_t* memory_allocator_custom_create(
    void* (*alloc)(void* user_data, uint64_t size),
    void (*free)(void* user_data, void* ptr),
    void* (*realloc)(void* user_data, void* ptr, uint64_t new_size),
    void* user_data
);

// 设置自定义分配器的销毁函数
void memory_allocator_set_custom_destroy(MemoryAllocator_t* allocator, void (*destroy)(void* user_data));
```

## 4. 架构设计

### 4.1 MemoryAllocator模块架构

```
┌─────────────────────────────────────────────────┐
│        MemoryAllocator Module                    │
├─────────────────────────────────────────────────┤
│  Allocator Interface                           │
│  - alloc(), free(), realloc()                   │
├─────────────────────────────────────────────────┤
│  Built-in Allocators                           │
│  - System, Arena, Pool, Linear, Stack          │
├─────────────────────────────────────────────────┤
│  Custom Allocator                              │
│  - Custom allocators                          │
├─────────────────────────────────────────────────┤
│  Statistics & Debug                           │
│  - get_stats(), check_leaks()                 │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
System APIs     User Allocators
(malloc/free)    (custom)
```

### 4.2 分配器类型对比

| 分配器 | 时间复杂度 | 适用场景 | 特点 |
|--------|-----------|---------|------|
| System | O(n) | 通用 | 直接调用系统malloc |
| Arena | O(1) | 临时分配 | 一次性释放 |
| Pool | O(1) | 固定大小 | 对象池 |
| Linear | O(1) | 顺序分配 | 不可单独释放 |
| Stack | O(1) | LIFO | 栈式分配 |

## 5. 实现细节

### 5.1 系统分配器

```c
void* system_alloc(void* user_data, uint64_t size) {
    return malloc(size);
}

void system_free(void* user_data, void* ptr) {
    free(ptr);
}

void* system_realloc(void* user_data, void* ptr, uint64_t new_size) {
    return realloc(ptr, new_size);
}

MemoryAllocator_t* memory_allocator_system_create(void) {
    MemoryAllocator_t* allocator = (MemoryAllocator_t*)malloc(sizeof(MemoryAllocator_t));
    if (!allocator) {
        return NULL;
    }
    
    allocator->alloc = system_alloc;
    allocator->free = system_free;
    allocator->realloc = system_realloc;
    allocator->alloc_aligned = NULL;  // 使用默认实现
    allocator->destroy = NULL;  // 系统分配器不需要销毁
    allocator->user_data = NULL;
    
    return allocator;
}
```

### 5.2 Arena分配器

```c
typedef struct ArenaAllocator {
    uint8_t* buffer;
    uint64_t capacity;
    uint64_t offset;
    MemoryAllocator_t* backing_allocator;  // 支持扩容
} ArenaAllocator_t;

void* arena_alloc(void* user_data, uint64_t size) {
    ArenaAllocator_t* arena = (ArenaAllocator_t*)user_data;
    
    // 对齐到8字节
    uint64_t aligned_offset = (arena->offset + 7) & ~7ULL;
    
    // 检查容量
    if (aligned_offset + size > arena->capacity) {
        // 可以选择扩容或返回NULL
        return NULL;
    }
    
    arena->offset = aligned_offset + size;
    return arena->buffer + aligned_offset;
}

void memory_allocator_arena_reset(MemoryAllocator_t* allocator) {
    ArenaAllocator_t* arena = (ArenaAllocator_t*)allocator->user_data;
    arena->offset = 0;
}
```

### 5.3 内存池分配器

```c
typedef struct PoolAllocator {
    void** free_list;
    uint64_t block_size;
    uint64_t block_count;
    uint64_t allocated_count;
    MemoryAllocator_t* backing_allocator;
} PoolAllocator_t;

void* pool_alloc(void* user_data, uint64_t size) {
    PoolAllocator_t* pool = (PoolAllocator_t*)user_data;
    
    if (size > pool->block_size) {
        return NULL;  // 请求的块太大
    }
    
    if (pool->free_list == NULL) {
        // 分配新块
        return memory_allocator_alloc(pool->backing_allocator, pool->block_size);
    }
    
    // 从空闲列表获取块
    void* block = pool->free_list;
    pool->free_list = *(void**)block;
    pool->allocated_count++;
    
    return block;
}

void pool_free(void* user_data, void* ptr) {
    PoolAllocator_t* pool = (PoolAllocator_t*)user_data;
    
    // 将块添加到空闲列表
    *(void**)ptr = pool->free_list;
    pool->free_list = ptr;
    pool->allocated_count--;
}
```

### 5.4 对齐分配

```c
void* memory_allocator_alloc_aligned_default(MemoryAllocator_t* allocator, uint64_t size, uint64_t alignment) {
    if (allocator->alloc_aligned != NULL) {
        return allocator->alloc_aligned(allocator, size, alignment);
    }
    
    // 默认实现：分配额外空间用于对齐
    uint64_t total_size = size + alignment + sizeof(uint64_t);
    uint8_t* raw = (uint8_t*)allocator->alloc(allocator, total_size);
    
    if (!raw) {
        return NULL;
    }
    
    // 计算对齐地址
    uint64_t aligned_address = ((uint64_t)(raw + sizeof(uint64_t) + alignment - 1)) & ~(alignment - 1);
    uint8_t* aligned_ptr = (uint8_t*)aligned_address;
    
    // 存储原始指针在块前
    *(uint64_t*)(aligned_ptr - sizeof(uint64_t)) = (uint64_t)raw;
    
    return aligned_ptr;
}

void memory_allocator_free_aligned_default(MemoryAllocator_t* allocator, void* ptr) {
    if (!ptr) {
        return;
    }
    
    // 获取原始指针
    uint8_t* aligned_ptr = (uint8_t*)ptr;
    uint64_t* raw_ptr = (uint64_t*)(aligned_ptr - sizeof(uint64_t));
    
    allocator->free(allocator, (void*)*raw_ptr);
}
```

## 6. 使用示例

### 6.1 系统分配器

```c
#include "memory_allocator.h"

void system_allocator_example(void) {
    // 创建系统分配器
    MemoryAllocator_t* allocator = memory_allocator_system_create();
    
    // 分配内存
    int* array = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    
    // 使用内存
    for (int i = 0; i < 10; ++i) {
        array[i] = i;
    }
    
    // 释放内存
    memory_allocator_free(allocator, array);
    
    // 打印统计信息
    memory_allocator_print_stats(allocator);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.2 Arena分配器

```c
void arena_allocator_example(void) {
    // 创建Arena分配器
    MemoryAllocator_t* allocator = memory_allocator_arena_create(1024 * 1024);  // 1MB
    
    // 分配内存
    int* array1 = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    float* array2 = (float*)memory_allocator_alloc(allocator, 10 * sizeof(float));
    
    // 使用内存
    for (int i = 0; i < 10; ++i) {
        array1[i] = i;
        array2[i] = i * 1.0f;
    }
    
    // 打印统计信息
    AllocatorStats_t stats = memory_allocator_get_stats(allocator);
    printf("Current bytes: %lu\n", stats.current_bytes);
    
    // 重置Arena（一次性释放所有分配）
    memory_allocator_arena_reset(allocator);
    
    // 再次分配（使用之前的内存）
    array1 = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.3 内存池分配器

```c
void pool_allocator_example(void) {
    // 创建内存池分配器（块大小64字节，最多1024个块）
    MemoryAllocator_t* allocator = memory_allocator_pool_create(64, 1024);
    
    // 分配多个块
    void* blocks[10];
    for (int i = 0; i < 10; ++i) {
        blocks[i] = memory_allocator_alloc(allocator, 32);
        printf("Allocated block %d: %p\n", i, blocks[i]);
    }
    
    // 释放部分块
    for (int i = 0; i < 5; ++i) {
        memory_allocator_free(allocator, blocks[i]);
    }
    
    // 再次分配（会重用释放的块）
    void* new_block = memory_allocator_alloc(allocator, 32);
    printf("Reused block: %p\n", new_block);
    
    // 打印统计信息
    memory_allocator_print_stats(allocator);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.4 线性分配器

```c
void linear_allocator_example(void) {
    // 创建线性分配器
    MemoryAllocator_t* allocator = memory_allocator_linear_create(1024 * 1024);  // 1MB
    
    // 分配内存
    int* array1 = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    float* array2 = (float*)memory_allocator_alloc(allocator, 10 * sizeof(float));
    
    // 标记当前位置
    uint64_t mark = memory_allocator_linear_mark(allocator);
    
    // 分配更多内存
    double* array3 = (double*)memory_allocator_alloc(allocator, 10 * sizeof(double));
    
    // 回退到标记位置（释放array3）
    memory_allocator_linear_reset_to_mark(allocator, mark);
    
    // 再次分配（会重用array3的内存）
    array3 = (double*)memory_allocator_alloc(allocator, 10 * sizeof(double));
    
    // 完全重置
    memory_allocator_linear_reset(allocator);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.5 栈分配器

```c
void stack_allocator_example(void) {
    // 创建栈分配器
    MemoryAllocator_t* allocator = memory_allocator_stack_create(1024 * 1024);  // 1MB
    
    // 入栈分配
    memory_allocator_stack_push(allocator, 10 * sizeof(int));
    int* array1 = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    
    memory_allocator_stack_push(allocator, 10 * sizeof(float));
    float* array2 = (float*)memory_allocator_alloc(allocator, 10 * sizeof(float));
    
    // 获取栈深度
    printf("Stack depth: %lu\n", memory_allocator_stack_depth(allocator));
    
    // 出栈（释放array2）
    memory_allocator_stack_pop(allocator);
    
    // 再次出栈（释放array1）
    memory_allocator_stack_pop(allocator);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.6 对齐分配

```c
void aligned_alloc_example(void) {
    // 创建系统分配器
    MemoryAllocator_t* allocator = memory_allocator_system_create();
    
    // 对齐分配（对齐到16字节）
    void* aligned_ptr = memory_allocator_alloc_aligned(allocator, 64, 16);
    printf("Aligned ptr: %p (alignment: %lu)\n", aligned_ptr, (uint64_t)aligned_ptr % 16);
    
    // 释放
    memory_allocator_free(allocator, aligned_ptr);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.7 自定义分配器

```c
void* custom_alloc(void* user_data, uint64_t size) {
    printf("Custom alloc: %lu bytes\n", size);
    return malloc(size);
}

void custom_free(void* user_data, void* ptr) {
    printf("Custom free: %p\n", ptr);
    free(ptr);
}

void custom_allocator_example(void) {
    // 创建自定义分配器
    MemoryAllocator_t* allocator = memory_allocator_custom_create(
        custom_alloc,
        custom_free,
        NULL,
        NULL
    );
    
    // 使用自定义分配器
    int* array = (int*)memory_allocator_alloc(allocator, 10 * sizeof(int));
    
    // 释放
    memory_allocator_free(allocator, array);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

### 6.8 调试模式

```c
void debug_mode_example(void) {
    // 创建系统分配器
    MemoryAllocator_t* allocator = memory_allocator_system_create();
    
    // 启用调试模式
    memory_allocator_enable_debug(allocator);
    
    // 分配内存
    void* ptr1 = memory_allocator_alloc(allocator, 64);
    void* ptr2 = memory_allocator_alloc(allocator, 64);
    void* ptr3 = memory_allocator_alloc(allocator, 64);
    
    // 释放部分内存
    memory_allocator_free(allocator, ptr2);
    
    // 检查内存泄漏
    bool has_leaks = memory_allocator_check_leaks(allocator);
    if (has_leaks) {
        printf("Memory leaks detected!\n");
    }
    
    // 禁用调试模式
    memory_allocator_disable_debug(allocator);
    
    // 销毁分配器
    memory_allocator_destroy(allocator);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 分配器 | 分配 | 释放 | 重新分配 |
|--------|------|------|---------|
| System | O(n) | O(1) | O(n) |
| Arena | O(1) | O(1) (批量) | 不支持 |
| Pool | O(1) | O(1) | 不支持 |
| Linear | O(1) | O(1) (批量) | 不支持 |
| Stack | O(1) | O(1) | 不支持 |

### 7.2 空间复杂度

- **系统分配器**：无额外开销
- **Arena分配器**：O(n) + 固定开销
- **内存池分配器**：O(n) + 链表开销
- **线性分配器**：O(n) + 偏移量开销
- **栈分配器**：O(n) + 栈指针开销

### 7.3 优化策略

- **批量分配**：Arena和Linear分配器支持批量释放
- **对象复用**：Pool分配器复用释放的块
- **对齐分配**：使用SIMD友好的对齐
- **内存局部性**：Arena分配器提高缓存命中率

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 分配内存             │                    │
    │ alloc()              │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **MemoryAllocator本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的MemoryAllocator

## 9. 测试策略

### 9.1 单元测试

```c
void test_system_allocator(void) {
    MemoryAllocator_t* allocator = memory_allocator_system_create();
    
    void* ptr = memory_allocator_alloc(allocator, 100);
    assert(ptr != NULL);
    
    memory_allocator_free(allocator, ptr);
    
    memory_allocator_destroy(allocator);
}

void test_arena_allocator(void) {
    MemoryAllocator_t* allocator = memory_allocator_arena_create(1024);
    
    void* ptr1 = memory_allocator_alloc(allocator, 100);
    void* ptr2 = memory_allocator_alloc(allocator, 200);
    
    assert(ptr1 != NULL);
    assert(ptr2 != NULL);
    
    memory_allocator_arena_reset(allocator);
    
    memory_allocator_destroy(allocator);
}

void test_pool_allocator(void) {
    MemoryAllocator_t* allocator = memory_allocator_pool_create(64, 100);
    
    void* ptr = memory_allocator_alloc(allocator, 32);
    assert(ptr != NULL);
    
    memory_allocator_free(allocator, ptr);
    
    memory_allocator_destroy(allocator);
}
```

### 9.2 性能测试

```c
void test_allocator_performance(void) {
    const int ITERATIONS = 100000;
    
    // System allocator
    MemoryAllocator_t* system_allocator = memory_allocator_system_create();
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < ITERATIONS; ++i) {
        void* ptr = memory_allocator_alloc(system_allocator, 64);
        memory_allocator_free(system_allocator, ptr);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("System allocator: %lu us\n", end - start);
    
    // Pool allocator
    MemoryAllocator_t* pool_allocator = memory_allocator_pool_create(64, 100);
    start = platform_get_current_time_us();
    
    for (int i = 0; i < ITERATIONS; ++i) {
        void* ptr = memory_allocator_alloc(pool_allocator, 64);
        memory_allocator_free(pool_allocator, ptr);
    }
    
    end = platform_get_current_time_us();
    printf("Pool allocator: %lu us\n", end - start);
    
    memory_allocator_destroy(system_allocator);
    memory_allocator_destroy(pool_allocator);
}
```

### 9.3 边界测试

```c
void test_allocator_edge_cases(void) {
    MemoryAllocator_t* allocator = memory_allocator_system_create();
    
    // 分配0字节
    void* ptr = memory_allocator_alloc(allocator, 0);
    // 行为取决于实现，可能返回NULL或最小分配
    
    // 释放NULL
    memory_allocator_free(allocator, NULL);  // 应该安全
    
    // 重新分配NULL
    ptr = memory_allocator_realloc(allocator, NULL, 100);
    assert(ptr != NULL);
    
    memory_allocator_free(allocator, ptr);
    memory_allocator_destroy(allocator);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 线程本地分配器：支持线程本地缓存
- 分层分配器：多级分配策略
- 内存映射：支持大文件映射
- 共享内存：支持跨进程共享

### 10.2 性能优化

- SIMD加速：批量内存操作
- 预取：优化内存访问模式
- 无锁实现：无锁分配器
- 压缩分配器：压缩空闲内存
