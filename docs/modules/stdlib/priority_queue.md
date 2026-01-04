# PriorityQueue 模块设计文档

## 1. 模块概述

**模块名称**：PriorityQueue  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/priority_queue.h`, `src/stdlib/src/priority_queue.c`  
**职责**：提供优先队列实现（基于最小堆）

### 1.1 设计目标

- 高效插入/删除：O(log n) 插入和删除
- 快速获取优先级最高的元素：O(1)
- 泛型支持：通过void*实现泛型
- 灵活优先级：支持自定义比较函数

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 添加元素 | 添加到优先队列 |
| 删除元素 | 删除并返回优先级最高的元素 |
| 查看元素 | 查看但不删除优先级最高的元素 |
| 批量操作 | 构建优先队列、合并优先队列 |

## 2. 数据结构设计

### 2.1 PriorityQueue结构

```c
typedef struct PriorityQueue {
    void** heap;           // 堆数组
    uint64_t size;         // 当前大小
    uint64_t capacity;     // 容量
    int (*comparator)(const void*, const void*);  // 比较函数
    void (*destructor)(void*);  // 元素析构函数
} PriorityQueue_t;
```

### 2.2 最小堆的内存布局

```
PriorityQueue_t
├── heap ──────> [ptr1][ptr2][ptr3][ptr4][unused...]
├── size (4)
├── capacity (8)
├── comparator (less than)
└── destructor (NULL)

Heap structure (min-heap):
         ptr1 (min)
        /    \
     ptr2    ptr3
     /  \    /  \
   ptr4 ptr5 ptr6 ptr7

Index mapping:
- Parent: (i - 1) / 2
- Left child: i * 2 + 1
- Right child: i * 2 + 2
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建优先队列
PriorityQueue_t* priority_queue_create(uint64_t initial_capacity, int (*comparator)(const void*, const void*));

// 创建优先队列（带析构函数）
PriorityQueue_t* priority_queue_create_with_destructor(uint64_t initial_capacity, int (*comparator)(const void*, const void*), void (*destructor)(void*));

// 销毁优先队列
void priority_queue_destroy(PriorityQueue_t* queue);

// 清空优先队列
void priority_queue_clear(PriorityQueue_t* queue);
```

### 3.2 基本操作

```c
// 获取大小
uint64_t priority_queue_size(const PriorityQueue_t* queue);

// 获取容量
uint64_t priority_queue_capacity(const PriorityQueue_t* queue);

// 判断是否为空
bool priority_queue_is_empty(const PriorityQueue_t* queue);
```

### 3.3 添加元素

```c
// 添加元素
int priority_queue_push(PriorityQueue_t* queue, void* element);

// 批量添加元素
int priority_queue_push_all(PriorityQueue_t* queue, void** elements, uint64_t count);
```

### 3.4 删除元素

```c
// 删除并返回优先级最高的元素
void* priority_queue_pop(PriorityQueue_t* queue);

// 删除指定元素
bool priority_queue_remove(PriorityQueue_t* queue, void* element);
```

### 3.5 访问元素

```c
// 查看优先级最高的元素（不删除）
void* priority_queue_peek(const PriorityQueue_t* queue);

// 查看优先级最高的元素（不删除）
void* priority_queue_top(const PriorityQueue_t* queue);
```

### 3.6 批量操作

```c
// 从数组构建优先队列（O(n)）
PriorityQueue_t* priority_queue_from_array(void** elements, uint64_t count, int (*comparator)(const void*, const void*));

// 合并两个优先队列
PriorityQueue_t* priority_queue_merge(PriorityQueue_t* queue1, PriorityQueue_t* queue2);
```

### 3.7 其他操作

```c
// 更新指定元素的优先级
bool priority_queue_update(PriorityQueue_t* queue, void* old_element, void* new_element);

// 转换为数组
void** priority_queue_to_array(const PriorityQueue_t* queue, uint64_t* out_size);

// 排序（弹出所有元素）
void** priority_queue_sort(PriorityQueue_t* queue, uint64_t* out_size);
```

## 4. 架构设计

### 4.1 PriorityQueue模块架构

```
┌─────────────────────────────────────────────────┐
│         PriorityQueue Module                     │
├─────────────────────────────────────────────────┤
│  Queue Creation/Destroy                          │
│  - priority_queue_create()                      │
│  - priority_queue_destroy()                     │
├─────────────────────────────────────────────────┤
│  Heap Operations                                  │
│  - push(), pop(), peek()                         │
├─────────────────────────────────────────────────┤
│  Batch Operations                                │
│  - push_all(), from_array(), merge()             │
├─────────────────────────────────────────────────┤
│  Other Operations                                │
│  - update(), sort()                             │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
MemoryAllocator   void*[] (heap)
  (allocation)    (min-heap)
```

### 4.2 最小堆结构

```
Min-heap invariant: parent <= children

         1 (root, min)
        /    \
       3      2
      / \    / \
     5   4  6   7

Array representation: [1, 3, 2, 5, 4, 6, 7]
```

## 5. 实现细节

### 5.1 上浮操作（heapify_up）

```c
static void heapify_up(PriorityQueue_t* queue, uint64_t index) {
    while (index > 0) {
        uint64_t parent = (index - 1) / 2;
        
        if (queue->comparator(queue->heap[index], queue->heap[parent]) < 0) {
            // 交换当前节点和父节点
            void* temp = queue->heap[index];
            queue->heap[index] = queue->heap[parent];
            queue->heap[parent] = temp;
            
            index = parent;
        } else {
            break;
        }
    }
}
```

### 5.2 下沉操作（heapify_down）

```c
static void heapify_down(PriorityQueue_t* queue, uint64_t index) {
    uint64_t size = queue->size;
    
    while (1) {
        uint64_t left = index * 2 + 1;
        uint64_t right = index * 2 + 2;
        uint64_t smallest = index;
        
        // 找到最小的节点
        if (left < size && queue->comparator(queue->heap[left], queue->heap[smallest]) < 0) {
            smallest = left;
        }
        
        if (right < size && queue->comparator(queue->heap[right], queue->heap[smallest]) < 0) {
            smallest = right;
        }
        
        if (smallest != index) {
            // 交换当前节点和最小子节点
            void* temp = queue->heap[index];
            queue->heap[index] = queue->heap[smallest];
            queue->heap[smallest] = temp;
            
            index = smallest;
        } else {
            break;
        }
    }
}
```

### 5.3 添加元素

```c
int priority_queue_push(PriorityQueue_t* queue, void* element) {
    // 扩容
    if (queue->size >= queue->capacity) {
        uint64_t new_capacity = queue->capacity == 0 ? 16 : queue->capacity * 2;
        void** new_heap = realloc(queue->heap, new_capacity * sizeof(void*));
        if (!new_heap) {
            return -1;
        }
        queue->heap = new_heap;
        queue->capacity = new_capacity;
    }
    
    // 添加到末尾
    queue->heap[queue->size] = element;
    queue->size++;
    
    // 上浮
    heapify_up(queue, queue->size - 1);
    
    return 0;
}
```

### 5.4 删除元素

```c
void* priority_queue_pop(PriorityQueue_t* queue) {
    if (queue->size == 0) {
        return NULL;
    }
    
    // 保存根节点
    void* root = queue->heap[0];
    
    // 将最后一个元素移到根节点
    queue->heap[0] = queue->heap[queue->size - 1];
    queue->size--;
    
    // 下沉
    heapify_down(queue, 0);
    
    return root;
}
```

### 5.5 从数组构建堆

```c
PriorityQueue_t* priority_queue_from_array(void** elements, uint64_t count, int (*comparator)(const void*, const void*)) {
    PriorityQueue_t* queue = (PriorityQueue_t*)malloc(sizeof(PriorityQueue_t));
    if (!queue) {
        return NULL;
    }
    
    queue->heap = (void**)malloc(count * sizeof(void*));
    if (!queue->heap) {
        free(queue);
        return NULL;
    }
    
    // 复制数组
    memcpy(queue->heap, elements, count * sizeof(void*));
    queue->size = count;
    queue->capacity = count;
    queue->comparator = comparator;
    queue->destructor = NULL;
    
    // 构建堆（从最后一个非叶子节点开始下沉）
    for (int64_t i = count / 2 - 1; i >= 0; --i) {
        heapify_down(queue, i);
    }
    
    return queue;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "priority_queue.h"

int int_comparator(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

void basic_usage_example(void) {
    // 创建优先队列（最小堆）
    PriorityQueue_t* queue = priority_queue_create(16, int_comparator);
    
    // 添加元素
    int values[] = {30, 10, 20, 50, 40};
    for (int i = 0; i < 5; ++i) {
        priority_queue_push(queue, &values[i]);
    }
    
    // 查看最小元素
    int* min = (int*)priority_queue_peek(queue);
    printf("Min element: %d\n", *min);
    
    // 弹出元素
    while (!priority_queue_is_empty(queue)) {
        int* value = (int*)priority_queue_pop(queue);
        printf("%d ", *value);
    }
    printf("\n");
    
    // 销毁
    priority_queue_destroy(queue);
}
```

### 6.2 最大堆

```c
int int_comparator_desc(const void* a, const void* b) {
    return (*(int*)b - *(int*)a);
}

void max_heap_example(void) {
    // 创建优先队列（最大堆）
    PriorityQueue_t* queue = priority_queue_create(16, int_comparator_desc);
    
    int values[] = {30, 10, 20, 50, 40};
    for (int i = 0; i < 5; ++i) {
        priority_queue_push(queue, &values[i]);
    }
    
    // 查看最大元素
    int* max = (int*)priority_queue_peek(queue);
    printf("Max element: %d\n", *max);
    
    // 弹出元素（降序）
    while (!priority_queue_is_empty(queue)) {
        int* value = (int*)priority_queue_pop(queue);
        printf("%d ", *value);
    }
    printf("\n");
    
    priority_queue_destroy(queue);
}
```

### 6.3 任务调度

```c
typedef struct Task {
    int priority;
    const char* name;
} Task_t;

int task_comparator(const void* a, const void* b) {
    Task_t* task_a = (Task_t*)a;
    Task_t* task_b = (Task_t*)b;
    return task_a->priority - task_b->priority;
}

void task_scheduling_example(void) {
    PriorityQueue_t* queue = priority_queue_create(16, task_comparator);
    
    Task_t tasks[] = {
        {3, "Low priority"},
        {1, "High priority"},
        {2, "Medium priority"}
    };
    
    for (int i = 0; i < 3; ++i) {
        priority_queue_push(queue, &tasks[i]);
    }
    
    // 按优先级执行任务
    while (!priority_queue_is_empty(queue)) {
        Task_t* task = (Task_t*)priority_queue_pop(queue);
        printf("Executing: %s (priority %d)\n", task->name, task->priority);
    }
    
    priority_queue_destroy(queue);
}
```

### 6.4 从数组构建

```c
void build_from_array_example(void) {
    int values[] = {30, 10, 20, 50, 40};
    
    // 从数组构建堆（O(n)）
    PriorityQueue_t* queue = priority_queue_from_array((void**)values, 5, int_comparator);
    
    // 弹出元素（升序）
    while (!priority_queue_is_empty(queue)) {
        int* value = (int*)priority_queue_pop(queue);
        printf("%d ", *value);
    }
    printf("\n");
    
    priority_queue_destroy(queue);
}
```

### 6.5 排序

```c
void sort_example(void) {
    int values[] = {30, 10, 20, 50, 40};
    
    // 从数组构建堆
    PriorityQueue_t* queue = priority_queue_from_array((void**)values, 5, int_comparator);
    
    // 排序（弹出所有元素）
    uint64_t size;
    void** sorted = priority_queue_sort(queue, &size);
    
    // 打印排序结果
    for (uint64_t i = 0; i < size; ++i) {
        printf("%d ", *(int*)sorted[i]);
    }
    printf("\n");
    
    free(sorted);
    priority_queue_destroy(queue);
}
```

### 6.6 合并优先队列

```c
void merge_example(void) {
    int values1[] = {10, 20, 30};
    int values2[] = {15, 25, 35};
    
    PriorityQueue_t* queue1 = priority_queue_from_array((void**)values1, 3, int_comparator);
    PriorityQueue_t* queue2 = priority_queue_from_array((void**)values2, 3, int_comparator);
    
    // 合并优先队列
    PriorityQueue_t* merged = priority_queue_merge(queue1, queue2);
    
    // 弹出元素
    while (!priority_queue_is_empty(merged)) {
        int* value = (int*)priority_queue_pop(merged);
        printf("%d ", *value);
    }
    printf("\n");
    
    priority_queue_destroy(queue1);
    priority_queue_destroy(queue2);
    priority_queue_destroy(merged);
}
```

### 6.7 自定义对象

```c
typedef struct Player {
    int level;
    const char* name;
} Player_t;

int player_comparator(const void* a, const void* b) {
    Player_t* player_a = (Player_t*)a;
    Player_t* player_b = (Player_t*)b;
    // 按等级降序排列
    return player_b->level - player_a->level;
}

void custom_object_example(void) {
    PriorityQueue_t* queue = priority_queue_create(16, player_comparator);
    
    Player_t players[] = {
        {10, "Alice"},
        {5, "Bob"},
        {15, "Charlie"}
    };
    
    for (int i = 0; i < 3; ++i) {
        priority_queue_push(queue, &players[i]);
    }
    
    // 按等级降序弹出
    while (!priority_queue_is_empty(queue)) {
        Player_t* player = (Player_t*)priority_queue_pop(queue);
        printf("%s (level %d)\n", player->name, player->level);
    }
    
    priority_queue_destroy(queue);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| push() | O(log n) | 添加元素 |
| pop() | O(log n) | 删除并返回最小元素 |
| peek() | O(1) | 查看最小元素 |
| is_empty() | O(1) | 判断是否为空 |
| size() | O(1) | 获取大小 |
| from_array() | O(n) | 从数组构建堆 |
| sort() | O(n log n) | 堆排序 |

### 7.2 空间复杂度

- **空间复杂度**：O(n)
- **内存开销**：每个元素一个指针（8 bytes）

### 7.3 优化策略

- **预分配**：`priority_queue_create()`指定初始容量
- **批量构建**：`from_array()`比多次push更高效（O(n) vs O(n log n)）
- **内存池**：频繁创建/销毁时使用内存池

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 添加元素              │                    │
    │ push()               │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **PriorityQueue本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的PriorityQueue

## 9. 测试策略

### 9.1 单元测试

```c
void test_priority_queue_basic(void) {
    PriorityQueue_t* queue = priority_queue_create(16, int_comparator);
    
    int values[] = {30, 10, 20};
    priority_queue_push(queue, &values[0]);
    priority_queue_push(queue, &values[1]);
    priority_queue_push(queue, &values[2]);
    
    assert(priority_queue_size(queue) == 3);
    assert(*(int*)priority_queue_peek(queue) == 10);
    
    int* min = (int*)priority_queue_pop(queue);
    assert(*min == 10);
    assert(priority_queue_size(queue) == 2);
    
    priority_queue_destroy(queue);
}

void test_priority_queue_order(void) {
    PriorityQueue_t* queue = priority_queue_create(16, int_comparator);
    
    int values[] = {30, 10, 20, 50, 40};
    for (int i = 0; i < 5; ++i) {
        priority_queue_push(queue, &values[i]);
    }
    
    int prev = INT_MIN;
    while (!priority_queue_is_empty(queue)) {
        int* value = (int*)priority_queue_pop(queue);
        assert(*value >= prev);
        prev = *value;
    }
    
    priority_queue_destroy(queue);
}

void test_priority_queue_from_array(void) {
    int values[] = {30, 10, 20, 50, 40};
    PriorityQueue_t* queue = priority_queue_from_array((void**)values, 5, int_comparator);
    
    assert(priority_queue_size(queue) == 5);
    assert(*(int*)priority_queue_peek(queue) == 10);
    
    priority_queue_destroy(queue);
}
```

### 9.2 性能测试

```c
void test_priority_queue_performance(void) {
    PriorityQueue_t* queue = priority_queue_create(100000, int_comparator);
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 100000; ++i) {
        int* value = malloc(sizeof(int));
        *value = i;
        priority_queue_push(queue, value);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 100K pushes\n", end - start);
    
    // 清理
    while (!priority_queue_is_empty(queue)) {
        free(priority_queue_pop(queue));
    }
    
    priority_queue_destroy(queue);
}
```

### 9.3 边界测试

```c
void test_priority_queue_edge_cases(void) {
    PriorityQueue_t* queue = priority_queue_create(16, int_comparator);
    
    // 空队列
    assert(priority_queue_is_empty(queue));
    assert(priority_queue_peek(queue) == NULL);
    assert(priority_queue_pop(queue) == NULL);
    
    // 添加一个元素
    int value = 10;
    priority_queue_push(queue, &value);
    assert(*(int*)priority_queue_peek(queue) == 10);
    
    priority_queue_destroy(queue);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 双端优先队列：支持获取最大和最小元素
- Fibonacci堆：更高效的合并操作
- 二项堆：支持高效的合并操作
- 可变优先级：支持动态更新元素优先级

### 10.2 性能优化

- SIMD加速：批量比较操作
- 缓存优化：优化堆操作的内存访问模式
- 分层堆：针对特定场景的优化
