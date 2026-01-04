# MinHeap 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: MinHeap（最小堆）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - MemoryAllocator（内存分配器）
  - Mutex（互斥锁）

### 1.2 设计目标
- 提通用的最小堆数据结构
- 支持任意可比较类型
- 高效的插入和删除
- 支持动态扩容
- 线程安全

### 1.3 核心功能
- 创建和销毁堆
- 插入元素
- 删除最小元素
- 查询最小元素
- 批量操作
- 堆化操作

## 2. 数据结构设计

```c
typedef int (*heap_compare_t)(const void* a, const void* b);
typedef void (*heap_free_t)(void* data);

typedef struct MinHeap {
    void** data;
    int capacity;
    int size;
    heap_compare_t compare;
    heap_free_t free_func;
    mutex_t mutex;
    char name[64];
} MinHeap;

typedef struct MinHeapStats {
    int size;
    int capacity;
    int64_t total_operations;
    int64_t insert_count;
    int64_t extract_count;
    double avg_heapify_time_ms;
} MinHeapStats;
```

## 3. 核心接口设计

```c
int min_heap_init(MinHeap* heap, heap_compare_t compare, heap_free_t free_func, const char* name);
int min_heap_destroy(MinHeap* heap);
int min_heap_clear(MinHeap* heap);
int min_heap_resize(MinHeap* heap, int new_capacity);
int min_heap_insert(MinHeap* heap, void* data);
void* min_heap_extract_min(MinHeap* heap);
void* min_heap_peek_min(MinHeap* heap);
int min_heap_sift_up(MinHeap* heap, int index);
int min_heap_sift_down(MinHeap* heap, int index);
int min_heap_heapify(MinHeap* heap);
int min_heap_get_stats(MinHeap* heap, MinHeapStats* stats);
```

## 4. 使用示例

```c
// 比较函数
int compare_int(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

MinHeap heap;
min_heap_init(&heap, compare_int, free, "int_heap");

// 插入
int values[] = {5, 3, 7, 1, 9};
for (int i = 0; i < 5; i++) {
    min_heap_insert(&heap, &values[i]);
}

// 取出最小值
int* min = (int*)min_heap_extract_min(&heap);

// 查询最小值
int* peek = (int*)min_heap_peek_min(&heap);

min_heap_destroy(&heap);
```

## 5. 实现细节
标准最小堆实现，parent = (i-1)/2, left = 2*i+1, right = 2*i+2。
