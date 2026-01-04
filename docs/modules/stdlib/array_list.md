# ArrayList 模块设计文档

## 1. 模块概述

**模块名称**：ArrayList  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/array_list.h`, `src/stdlib/src/array_list.c`  
**职责**：提供动态数组实现

### 1.1 设计目标

- 动态扩容：自动管理容量
- 高性能：O(1) 随机访问
- 泛型支持：通过void*实现泛型
- 类型安全：提供类型检查的宏

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 添加元素 | 在末尾/指定位置添加元素 |
| 删除元素 | 删除指定位置/范围的元素 |
| 访问元素 | O(1) 随机访问 |
| 查找元素 | 线性查找 |
| 批量操作 | 插入/删除多个元素 |

## 2. 数据结构设计

### 2.1 ArrayList结构

```c
typedef struct ArrayList {
    void** data;          // 数据数组
    uint64_t size;        // 当前大小
    uint64_t capacity;    // 容量
    void (*destructor)(void*);  // 元素析构函数
} ArrayList_t;
```

### 2.2 ArrayList的内存布局

```
ArrayList_t
├── data ──────> [ptr1][ptr2][ptr3][ptr4][unused...]
├── size (4)
├── capacity (8)
└── destructor (NULL)
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建ArrayList
ArrayList_t* array_list_create(uint64_t initial_capacity);

// 创建ArrayList（带析构函数）
ArrayList_t* array_list_create_with_destructor(uint64_t initial_capacity, void (*destructor)(void*));

// 销毁ArrayList（调用析构函数）
void array_list_destroy(ArrayList_t* list);

// 销毁ArrayList（不调用析构函数）
void array_list_destroy_without_destructor(ArrayList_t* list);
```

### 3.2 基本操作

```c
// 获取大小
uint64_t array_list_size(const ArrayList_t* list);

// 获取容量
uint64_t array_list_capacity(const ArrayList_t* list);

// 判断是否为空
bool array_list_is_empty(const ArrayList_t* list);

// 清空ArrayList（调用析构函数）
void array_list_clear(ArrayList_t* list);

// 清空ArrayList（不调用析构函数）
void array_list_clear_without_destructor(ArrayList_t* list);

// 收缩容量到合适大小
int array_list_shrink_to_fit(ArrayList_t* list);
```

### 3.3 添加元素

```c
// 在末尾添加元素
int array_list_add(ArrayList_t* list, void* element);

// 在指定位置插入元素
int array_list_insert(ArrayList_t* list, uint64_t index, void* element);

// 批量添加元素
int array_list_add_all(ArrayList_t* list, void** elements, uint64_t count);

// 在指定位置批量插入
int array_list_insert_all(ArrayList_t* list, uint64_t index, void** elements, uint64_t count);
```

### 3.4 删除元素

```c
// 删除指定位置的元素
void* array_list_remove(ArrayList_t* list, uint64_t index);

// 删除指定范围的元素
int array_list_remove_range(ArrayList_t* list, uint64_t start, uint64_t length);

// 删除指定元素（第一次出现）
bool array_list_remove_element(ArrayList_t* list, void* element);

// 删除所有匹配的元素
uint64_t array_list_remove_all(ArrayList_t* list, void* element);
```

### 3.5 访问元素

```c
// 获取指定位置的元素
void* array_list_get(const ArrayList_t* list, uint64_t index);

// 获取第一个元素
void* array_list_get_first(const ArrayList_t* list);

// 获取最后一个元素
void* array_list_get_last(const ArrayList_t* list);

// 设置指定位置的元素
void* array_list_set(ArrayList_t* list, uint64_t index, void* element);
```

### 3.6 查找元素

```c
// 查找元素（线性查找，使用==比较）
int64_t array_list_index_of(const ArrayList_t* list, void* element);

// 查找元素（从后往前查找）
int64_t array_list_last_index_of(const ArrayList_t* list, void* element);

// 查找元素（使用自定义比较函数）
int64_t array_list_find(const ArrayList_t* list, bool (*comparator)(const void*, const void*), void* target);

// 判断是否包含元素
bool array_list_contains(const ArrayList_t* list, void* element);
```

### 3.7 排序操作

```c
// 排序（使用qsort）
void array_list_sort(ArrayList_t* list, int (*comparator)(const void*, const void*));

// 反转
void array_list_reverse(ArrayList_t* list);

// 打乱顺序
void array_list_shuffle(ArrayList_t* list);
```

### 3.8 容量管理

```c
// 确保容量
int array_list_ensure_capacity(ArrayList_t* list, uint64_t min_capacity);

// 预留容量
int array_list_reserve(ArrayList_t* list, uint64_t new_capacity);

// 截断到指定大小
int array_list_truncate(ArrayList_t* list, uint64_t new_size);
```

### 3.9 迭代器

```c
// 迭代器结构
typedef struct ArrayListIterator {
    const ArrayList_t* list;
    uint64_t current;
    uint64_t last_returned;
} ArrayListIterator_t;

// 创建迭代器
ArrayListIterator_t array_list_iterator(const ArrayList_t* list);

// 判断是否有下一个
bool array_list_iterator_has_next(const ArrayListIterator_t* it);

// 获取下一个元素
void* array_list_iterator_next(ArrayListIterator_t* it);

// 重置迭代器
void array_list_iterator_reset(ArrayListIterator_t* it);
```

## 4. 架构设计

### 4.1 ArrayList模块架构

```
┌─────────────────────────────────────────────────┐
│             ArrayList Module                     │
├─────────────────────────────────────────────────┤
│  List Creation/Destroy                           │
│  - array_list_create()                           │
│  - array_list_destroy()                          │
├─────────────────────────────────────────────────┤
│  Element Operations                              │
│  - add(), insert(), remove(), get(), set()      │
├─────────────────────────────────────────────────┤
│  Search Operations                               │
│  - index_of(), find(), contains()                │
├─────────────────────────────────────────────────┤
│  Sort Operations                                  │
│  - sort(), reverse(), shuffle()                 │
├─────────────────────────────────────────────────┤
│  Iterator                                        │
│  - array_list_iterator()                         │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
MemoryAllocator   void*[]
  (allocation)    (elements)
```

### 4.2 扩容策略

```
Initial: capacity = 16
Add element: size = 1, capacity = 16
...
Add element: size = 16, capacity = 16
Add element: size = 17, capacity = 32 (翻倍)
```

## 5. 实现细节

### 5.1 自动扩容

```c
static int ensure_capacity(ArrayList_t* list, uint64_t min_capacity) {
    if (list->capacity >= min_capacity) {
        return 0;
    }
    
    // 翻倍扩容策略
    uint64_t new_capacity = list->capacity * 2;
    if (new_capacity < min_capacity) {
        new_capacity = min_capacity;
    }
    
    void** new_data = realloc(list->data, new_capacity * sizeof(void*));
    if (!new_data) {
        return -1;
    }
    
    list->data = new_data;
    list->capacity = new_capacity;
    return 0;
}
```

### 5.2 添加元素

```c
int array_list_add(ArrayList_t* list, void* element) {
    if (ensure_capacity(list, list->size + 1) != 0) {
        return -1;
    }
    
    list->data[list->size] = element;
    list->size++;
    
    return 0;
}

int array_list_insert(ArrayList_t* list, uint64_t index, void* element) {
    if (index > list->size) {
        return -1;
    }
    
    if (ensure_capacity(list, list->size + 1) != 0) {
        return -1;
    }
    
    // 移动元素
    memmove(list->data + index + 1, 
            list->data + index, 
            (list->size - index) * sizeof(void*));
    
    list->data[index] = element;
    list->size++;
    
    return 0;
}
```

### 5.3 删除元素

```c
void* array_list_remove(ArrayList_t* list, uint64_t index) {
    if (index >= list->size) {
        return NULL;
    }
    
    void* element = list->data[index];
    
    // 移动元素
    memmove(list->data + index, 
            list->data + index + 1, 
            (list->size - index - 1) * sizeof(void*));
    
    list->size--;
    
    return element;
}

void array_list_clear(ArrayList_t* list) {
    if (list->destructor) {
        for (uint64_t i = 0; i < list->size; ++i) {
            list->destructor(list->data[i]);
        }
    }
    
    list->size = 0;
}
```

### 5.4 排序

```c
void array_list_sort(ArrayList_t* list, int (*comparator)(const void*, const void*)) {
    if (!comparator || list->size <= 1) {
        return;
    }
    
    qsort(list->data, list->size, sizeof(void*), comparator);
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "array_list.h"

void basic_usage_example(void) {
    // 创建ArrayList
    ArrayList_t* list = array_list_create(16);
    
    // 添加元素
    int a = 10, b = 20, c = 30;
    array_list_add(list, &a);
    array_list_add(list, &b);
    array_list_add(list, &c);
    
    // 访问元素
    int* value = (int*)array_list_get(list, 1);
    printf("Value at index 1: %d\n", *value);
    
    // 获取大小
    printf("Size: %lu\n", array_list_size(list));
    
    // 销毁
    array_list_destroy(list);
}
```

### 6.2 使用析构函数

```c
void string_destructor(void* element) {
    String_t* str = (String_t*)element;
    string_destroy(str);
}

void destructor_example(void) {
    // 创建带析构函数的ArrayList
    ArrayList_t* list = array_list_create_with_destructor(16, string_destructor);
    
    // 添加String对象
    array_list_add(list, string_from_cstr("Hello"));
    array_list_add(list, string_from_cstr("World"));
    array_list_add(list, string_from_cstr("ArrayList"));
    
    // 销毁时自动调用析构函数
    array_list_destroy(list);
}
```

### 6.3 插入和删除

```c
void insert_remove_example(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[5] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        array_list_add(list, &values[i]);
    }
    
    // 在位置2插入
    int new_value = 25;
    array_list_insert(list, 2, &new_value);
    
    // 删除位置3的元素
    void* removed = array_list_remove(list, 3);
    printf("Removed: %d\n", *(int*)removed);
    
    // 销毁
    array_list_destroy(list);
}
```

### 6.4 查找元素

```c
bool int_comparator(const void* a, const void* b) {
    return (*(int*)a == *(int*)b);
}

void search_example(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        array_list_add(list, &values[i]);
    }
    
    // 查找元素
    int target = 30;
    int64_t index = array_list_find(list, int_comparator, &target);
    printf("Found at index: %lld\n", (long long)index);
    
    // 判断包含
    bool contains = array_list_contains(list, &values[2]);
    printf("Contains 30: %s\n", contains ? "true" : "false");
    
    array_list_destroy(list);
}
```

### 6.5 排序

```c
int int_comparator(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

void sort_example(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[] = {50, 10, 40, 20, 30};
    for (int i = 0; i < 5; ++i) {
        array_list_add(list, &values[i]);
    }
    
    // 排序
    array_list_sort(list, int_comparator);
    
    // 打印
    for (uint64_t i = 0; i < array_list_size(list); ++i) {
        int* value = (int*)array_list_get(list, i);
        printf("%d ", *value);
    }
    printf("\n");
    
    array_list_destroy(list);
}
```

### 6.6 迭代器

```c
void iterator_example(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        array_list_add(list, &values[i]);
    }
    
    // 使用迭代器遍历
    ArrayListIterator_t it = array_list_iterator(list);
    while (array_list_iterator_has_next(&it)) {
        int* value = (int*)array_list_iterator_next(&it);
        printf("%d ", *value);
    }
    printf("\n");
    
    array_list_destroy(list);
}
```

### 6.7 性能优化

```c
void performance_example(void) {
    // 预分配足够大的容量
    ArrayList_t* list = array_list_create(100000);
    
    // 批量添加
    for (int i = 0; i < 100000; ++i) {
        int* value = malloc(sizeof(int));
        *value = i;
        array_list_add(list, value);
    }
    
    printf("Size: %lu\n", array_list_size(list));
    
    // 清空（不调用析构函数）
    for (uint64_t i = 0; i < array_list_size(list); ++i) {
        free(array_list_get(list, i));
    }
    array_list_clear_without_destructor(list);
    
    array_list_destroy(list);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| get(index) | O(1) | 随机访问 |
| set(index) | O(1) | 设置元素 |
| add() | O(1) amortized | 末尾添加 |
| insert(index) | O(n) | 插入元素 |
| remove(index) | O(n) | 删除元素 |
| index_of() | O(n) | 查找元素 |
| sort() | O(n log n) | 排序 |

### 7.2 空间复杂度

- **空间复杂度**：O(n)
- **内存开销**：每个元素一个指针（8 bytes）

### 7.3 优化策略

- **预分配**：`reserve()`避免频繁扩容
- **批量操作**：`add_all()`减少多次扩容
- **内存对齐**：优化缓存命中率

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 添加元素              │                    │
    │ array_list_add()     │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **ArrayList本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的ArrayList

## 9. 测试策略

### 9.1 单元测试

```c
void test_array_list_basic(void) {
    ArrayList_t* list = array_list_create(16);
    
    int a = 10, b = 20;
    array_list_add(list, &a);
    array_list_add(list, &b);
    
    assert(array_list_size(list) == 2);
    assert(*(int*)array_list_get(list, 0) == 10);
    
    array_list_destroy(list);
}

void test_array_list_insert_remove(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[] = {10, 30};
    array_list_add(list, &values[0]);
    array_list_add(list, &values[1]);
    
    int new_value = 20;
    array_list_insert(list, 1, &new_value);
    
    assert(array_list_size(list) == 3);
    assert(*(int*)array_list_get(list, 1) == 20);
    
    void* removed = array_list_remove(list, 2);
    assert(*(int*)removed == 30);
    
    array_list_destroy(list);
}

void test_array_list_sort(void) {
    ArrayList_t* list = array_list_create(16);
    
    int values[] = {30, 10, 20};
    array_list_add(list, &values[0]);
    array_list_add(list, &values[1]);
    array_list_add(list, &values[2]);
    
    array_list_sort(list, int_comparator);
    
    assert(*(int*)array_list_get(list, 0) == 10);
    assert(*(int*)array_list_get(list, 1) == 20);
    assert(*(int*)array_list_get(list, 2) == 30);
    
    array_list_destroy(list);
}
```

### 9.2 性能测试

```c
void test_array_list_performance(void) {
    ArrayList_t* list = array_list_create(100000);
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 100000; ++i) {
        int* value = malloc(sizeof(int));
        *value = i;
        array_list_add(list, value);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 100K adds\n", end - start);
    
    // 清理
    for (uint64_t i = 0; i < array_list_size(list); ++i) {
        free(array_list_get(list, i));
    }
    array_list_clear_without_destructor(list);
    array_list_destroy(list);
}
```

### 9.3 边界测试

```c
void test_array_list_edge_cases(void) {
    ArrayList_t* list = array_list_create(16);
    
    // 空列表
    assert(array_list_is_empty(list));
    assert(array_list_size(list) == 0);
    
    // 越界访问
    assert(array_list_get(list, 0) == NULL);
    assert(array_list_remove(list, 0) == NULL);
    
    // 超出范围插入
    int value = 10;
    assert(array_list_insert(list, 100, &value) != 0);
    
    array_list_destroy(list);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 二分查找：`binary_search()`
- 去重：`unique()`
- 过滤：`filter()`
- 映射：`map()`
- 归约：`reduce()`
- 并集/交集/差集：`union()`, `intersection()`, `difference()`

### 10.2 性能优化

- SIMD加速：批量操作使用SIMD指令
- 分块分配：大数组使用分块分配
- 内存池：频繁创建/销毁时使用内存池
