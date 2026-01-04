# LinkedList 模块设计文档

## 1. 模块概述

**模块名称**：LinkedList  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/linked_list.h`, `src/stdlib/src/linked_list.c`  
**职责**：提供双向链表实现

### 1.1 设计目标

- 高效插入/删除：O(1) 插入和删除
- 双向遍历：支持双向迭代
- 泛型支持：通过void*实现泛型
- 类型安全：提供类型检查的宏

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 添加元素 | 在头部/尾部/指定位置添加 |
| 删除元素 | 删除指定元素/节点 |
| 访问元素 | 支持双向访问 |
| 查找元素 | 线性查找 |
| 迭代遍历 | 双向迭代器 |

## 2. 数据结构设计

### 2.1 链表节点结构

```c
typedef struct LinkedListNode {
    struct LinkedListNode* prev;
    struct LinkedListNode* next;
    void* data;
} LinkedListNode_t;
```

### 2.2 LinkedList结构

```c
typedef struct LinkedList {
    LinkedListNode_t* head;
    LinkedListNode_t* tail;
    uint64_t size;
    void (*destructor)(void*);
} LinkedList_t;
```

### 2.3 LinkedList的内存布局

```
LinkedList_t
├── head ──────> [prev:NULL][data][next:─────> ... [next:NULL]
├── tail ──────>                                      ↑
├── size (3)                                          │
└── destructor (NULL)                                 │
                                                      │
Node 1: [prev:NULL][data:ptr1][next:─────> Node 2: [prev:──────]
                                                 [data:ptr2][next:─────> Node 3
                                                                         [prev:──────]
                                                                         [data:ptr3]
                                                                         [next:NULL]
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建空链表
LinkedList_t* linked_list_create(void);

// 创建空链表（带析构函数）
LinkedList_t* linked_list_create_with_destructor(void (*destructor)(void*));

// 销毁链表（调用析构函数）
void linked_list_destroy(LinkedList_t* list);

// 清空链表（调用析构函数）
void linked_list_clear(LinkedList_t* list);

// 清空链表（不调用析构函数）
void linked_list_clear_without_destructor(LinkedList_t* list);
```

### 3.2 基本操作

```c
// 获取大小
uint64_t linked_list_size(const LinkedList_t* list);

// 判断是否为空
bool linked_list_is_empty(const LinkedList_t* list);

// 获取头节点
LinkedListNode_t* linked_list_get_head(const LinkedList_t* list);

// 获取尾节点
LinkedListNode_t* linked_list_get_tail(const LinkedList_t* list);

// 获取第一个元素
void* linked_list_get_first(const LinkedList_t* list);

// 获取最后一个元素
void* linked_list_get_last(const LinkedList_t* list);
```

### 3.3 添加元素

```c
// 在头部添加元素
LinkedListNode_t* linked_list_add_first(LinkedList_t* list, void* data);

// 在尾部添加元素
LinkedListNode_t* linked_list_add_last(LinkedList_t* list, void* data);

// 在指定节点前插入
LinkedListNode_t* linked_list_insert_before(LinkedList_t* list, LinkedListNode_t* node, void* data);

// 在指定节点后插入
LinkedListNode_t* linked_list_insert_after(LinkedList_t* list, LinkedListNode_t* node, void* data);
```

### 3.4 删除元素

```c
// 删除头节点
void* linked_list_remove_first(LinkedList_t* list);

// 删除尾节点
void* linked_list_remove_last(LinkedList_t* list);

// 删除指定节点
void* linked_list_remove_node(LinkedList_t* list, LinkedListNode_t* node);

// 删除指定元素（第一次出现）
bool linked_list_remove_element(LinkedList_t* list, void* data);

// 删除所有匹配的元素
uint64_t linked_list_remove_all(LinkedList_t* list, void* data);
```

### 3.5 查找元素

```c
// 查找元素（使用==比较）
LinkedListNode_t* linked_list_find_node(const LinkedList_t* list, void* data);

// 查找元素（使用自定义比较函数）
LinkedListNode_t* linked_list_find(const LinkedList_t* list, bool (*comparator)(const void*, const void*), void* target);

// 判断是否包含元素
bool linked_list_contains(const LinkedList_t* list, void* data);

// 获取指定索引的节点（O(n)）
LinkedListNode_t* linked_list_get_node_at(const LinkedList_t* list, uint64_t index);
```

### 3.6 节点操作

```c
// 获取节点数据
void* linked_list_node_get_data(const LinkedListNode_t* node);

// 设置节点数据
void* linked_list_node_set_data(LinkedListNode_t* node, void* data);

// 获取前一个节点
LinkedListNode_t* linked_list_node_get_prev(const LinkedListNode_t* node);

// 获取后一个节点
LinkedListNode_t* linked_list_node_get_next(const LinkedListNode_t* node);
```

### 3.7 排序操作

```c
// 排序（归并排序）
void linked_list_sort(LinkedList_t* list, int (*comparator)(const void*, const void*));

// 反转
void linked_list_reverse(LinkedList_t* list);
```

### 3.8 迭代器

```c
// 迭代器结构
typedef struct LinkedListIterator {
    LinkedListNode_t* current;
    LinkedListNode_t* last_returned;
} LinkedListIterator_t;

// 创建正向迭代器
LinkedListIterator_t linked_list_iterator(LinkedList_t* list);

// 创建反向迭代器
LinkedListIterator_t linked_list_reverse_iterator(LinkedList_t* list);

// 判断是否有下一个
bool linked_list_iterator_has_next(const LinkedListIterator_t* it);

// 获取下一个元素
void* linked_list_iterator_next(LinkedListIterator_t* it);

// 删除最后返回的元素
void* linked_list_iterator_remove(LinkedListIterator_t* it);
```

## 4. 架构设计

### 4.1 LinkedList模块架构

```
┌─────────────────────────────────────────────────┐
│            LinkedList Module                     │
├─────────────────────────────────────────────────┤
│  List Creation/Destroy                           │
│  - linked_list_create()                          │
│  - linked_list_destroy()                         │
├─────────────────────────────────────────────────┤
│  Element Operations                              │
│  - add_first(), add_last(), insert_before()      │
│  - remove_first(), remove_last()                │
├─────────────────────────────────────────────────┤
│  Search Operations                               │
│  - find(), find_node(), contains()               │
├─────────────────────────────────────────────────┤
│  Sort Operations                                  │
│  - sort(), reverse()                             │
├─────────────────────────────────────────────────┤
│  Iterator (Bidirectional)                         │
│  - linked_list_iterator()                       │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
MemoryAllocator   LinkedListNode[]
  (allocation)    (nodes)
```

### 4.2 双向链表结构

```
HEAD <---> Node1 <---> Node2 <---> Node3 <---> TAIL
          prev/next  prev/next  prev/next
```

## 5. 实现细节

### 5.1 创建节点

```c
static LinkedListNode_t* create_node(void* data) {
    LinkedListNode_t* node = (LinkedListNode_t*)malloc(sizeof(LinkedListNode_t));
    if (!node) {
        return NULL;
    }
    
    node->prev = NULL;
    node->next = NULL;
    node->data = data;
    
    return node;
}
```

### 5.2 在头部添加

```c
LinkedListNode_t* linked_list_add_first(LinkedList_t* list, void* data) {
    LinkedListNode_t* node = create_node(data);
    if (!node) {
        return NULL;
    }
    
    if (list->head == NULL) {
        // 空链表
        list->head = node;
        list->tail = node;
    } else {
        // 非空链表
        node->next = list->head;
        list->head->prev = node;
        list->head = node;
    }
    
    list->size++;
    return node;
}
```

### 5.3 在尾部添加

```c
LinkedListNode_t* linked_list_add_last(LinkedList_t* list, void* data) {
    LinkedListNode_t* node = create_node(data);
    if (!node) {
        return NULL;
    }
    
    if (list->tail == NULL) {
        // 空链表
        list->head = node;
        list->tail = node;
    } else {
        // 非空链表
        node->prev = list->tail;
        list->tail->next = node;
        list->tail = node;
    }
    
    list->size++;
    return node;
}
```

### 5.4 在指定节点前插入

```c
LinkedListNode_t* linked_list_insert_before(LinkedList_t* list, LinkedListNode_t* node, void* data) {
    if (node == NULL) {
        return linked_list_add_last(list, data);
    }
    
    LinkedListNode_t* new_node = create_node(data);
    if (!new_node) {
        return NULL;
    }
    
    new_node->prev = node->prev;
    new_node->next = node;
    
    if (node->prev == NULL) {
        // 插入到头部
        list->head = new_node;
    } else {
        node->prev->next = new_node;
    }
    
    node->prev = new_node;
    list->size++;
    
    return new_node;
}
```

### 5.5 删除节点

```c
void* linked_list_remove_node(LinkedList_t* list, LinkedListNode_t* node) {
    if (node == NULL) {
        return NULL;
    }
    
    void* data = node->data;
    
    if (node->prev == NULL) {
        // 删除头节点
        list->head = node->next;
    } else {
        node->prev->next = node->next;
    }
    
    if (node->next == NULL) {
        // 删除尾节点
        list->tail = node->prev;
    } else {
        node->next->prev = node->prev;
    }
    
    free(node);
    list->size--;
    
    return data;
}
```

### 5.6 归并排序

```c
static LinkedListNode_t* merge(LinkedListNode_t* left, LinkedListNode_t* right, int (*comparator)(const void*, const void*)) {
    LinkedListNode_t dummy = {NULL, NULL, NULL};
    LinkedListNode_t* tail = &dummy;
    
    while (left != NULL && right != NULL) {
        if (comparator(left->data, right->data) <= 0) {
            tail->next = left;
            left->prev = tail;
            left = left->next;
        } else {
            tail->next = right;
            right->prev = tail;
            right = right->next;
        }
        tail = tail->next;
    }
    
    if (left != NULL) {
        tail->next = left;
        left->prev = tail;
    } else {
        tail->next = right;
        right->prev = tail;
    }
    
    return dummy.next;
}

static LinkedListNode_t* merge_sort(LinkedListNode_t* head, int (*comparator)(const void*, const void*)) {
    if (head == NULL || head->next == NULL) {
        return head;
    }
    
    // 找到中间节点
    LinkedListNode_t* slow = head;
    LinkedListNode_t* fast = head->next;
    
    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
    }
    
    // 分割链表
    LinkedListNode_t* right = slow->next;
    slow->next = NULL;
    right->prev = NULL;
    
    // 递归排序
    LinkedListNode_t* left = merge_sort(head, comparator);
    right = merge_sort(right, comparator);
    
    // 合并
    return merge(left, right, comparator);
}

void linked_list_sort(LinkedList_t* list, int (*comparator)(const void*, const void*)) {
    if (comparator == NULL || list->size <= 1) {
        return;
    }
    
    list->head = merge_sort(list->head, comparator);
    
    // 重建tail指针
    LinkedListNode_t* node = list->head;
    while (node->next != NULL) {
        node = node->next;
    }
    list->tail = node;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "linked_list.h"

void basic_usage_example(void) {
    // 创建链表
    LinkedList_t* list = linked_list_create();
    
    // 添加元素
    int a = 10, b = 20, c = 30;
    linked_list_add_last(list, &a);
    linked_list_add_last(list, &b);
    linked_list_add_last(list, &c);
    
    // 访问元素
    int* first = (int*)linked_list_get_first(list);
    printf("First: %d\n", *first);
    
    int* last = (int*)linked_list_get_last(list);
    printf("Last: %d\n", *last);
    
    // 获取大小
    printf("Size: %lu\n", linked_list_size(list));
    
    // 销毁
    linked_list_destroy(list);
}
```

### 6.2 头部/尾部操作

```c
void head_tail_operations_example(void) {
    LinkedList_t* list = linked_list_create();
    
    // 在头部添加
    int values[] = {10, 20, 30};
    linked_list_add_first(list, &values[0]);
    linked_list_add_first(list, &values[1]);
    linked_list_add_first(list, &values[2]);
    
    // 删除头部
    void* removed = linked_list_remove_first(list);
    printf("Removed first: %d\n", *(int*)removed);
    
    // 删除尾部
    removed = linked_list_remove_last(list);
    printf("Removed last: %d\n", *(int*)removed);
    
    linked_list_destroy(list);
}
```

### 6.3 节点操作

```c
void node_operations_example(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30};
    linked_list_add_last(list, &values[0]);
    linked_list_add_last(list, &values[1]);
    linked_list_add_last(list, &values[2]);
    
    // 获取中间节点
    LinkedListNode_t* middle = linked_list_get_node_at(list, 1);
    
    // 在节点前插入
    int new_value = 15;
    linked_list_insert_before(list, middle, &new_value);
    
    // 在节点后插入
    new_value = 25;
    linked_list_insert_after(list, middle, &new_value);
    
    // 删除节点
    void* data = linked_list_remove_node(list, middle);
    printf("Removed node data: %d\n", *(int*)data);
    
    linked_list_destroy(list);
}
```

### 6.4 查找元素

```c
bool int_comparator(const void* a, const void* b) {
    return (*(int*)a == *(int*)b);
}

void search_example(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        linked_list_add_last(list, &values[i]);
    }
    
    // 查找元素
    int target = 30;
    LinkedListNode_t* node = linked_list_find(list, int_comparator, &target);
    if (node != NULL) {
        printf("Found: %d\n", *(int*)linked_list_node_get_data(node));
    }
    
    // 判断包含
    bool contains = linked_list_contains(list, &values[2]);
    printf("Contains 30: %s\n", contains ? "true" : "false");
    
    linked_list_destroy(list);
}
```

### 6.5 排序

```c
int int_comparator(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

void sort_example(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {50, 10, 40, 20, 30};
    for (int i = 0; i < 5; ++i) {
        linked_list_add_last(list, &values[i]);
    }
    
    // 排序
    linked_list_sort(list, int_comparator);
    
    // 打印
    LinkedListNode_t* node = linked_list_get_head(list);
    while (node != NULL) {
        printf("%d ", *(int*)linked_list_node_get_data(node));
        node = linked_list_node_get_next(node);
    }
    printf("\n");
    
    linked_list_destroy(list);
}
```

### 6.6 反转

```c
void reverse_example(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        linked_list_add_last(list, &values[i]);
    }
    
    // 反转
    linked_list_reverse(list);
    
    // 打印
    LinkedListNode_t* node = linked_list_get_head(list);
    while (node != NULL) {
        printf("%d ", *(int*)linked_list_node_get_data(node));
        node = linked_list_node_get_next(node);
    }
    printf("\n");
    
    linked_list_destroy(list);
}
```

### 6.7 迭代器

```c
void iterator_example(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        linked_list_add_last(list, &values[i]);
    }
    
    // 使用迭代器遍历
    LinkedListIterator_t it = linked_list_iterator(list);
    while (linked_list_iterator_has_next(&it)) {
        int* value = (int*)linked_list_iterator_next(&it);
        printf("%d ", *value);
    }
    printf("\n");
    
    linked_list_destroy(list);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| get_first() | O(1) | 获取头部 |
| get_last() | O(1) | 获取尾部 |
| add_first() | O(1) | 头部添加 |
| add_last() | O(1) | 尾部添加 |
| remove_first() | O(1) | 删除头部 |
| remove_last() | O(1) | 删除尾部 |
| insert_before() | O(1) | 节点前插入 |
| insert_after() | O(1) | 节点后插入 |
| remove_node() | O(1) | 删除指定节点 |
| find() | O(n) | 查找元素 |
| sort() | O(n log n) | 归并排序 |

### 7.2 空间复杂度

- **空间复杂度**：O(n)
- **内存开销**：每个节点三个指针（24 bytes）

### 7.3 优化策略

- **内存池**：频繁创建/销毁节点时使用内存池
- **批量操作**：减少多次分配
- **缓存友好**：优化节点分配模式

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 添加元素              │                    │
    │ add_last()           │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **LinkedList本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的LinkedList

## 9. 测试策略

### 9.1 单元测试

```c
void test_linked_list_basic(void) {
    LinkedList_t* list = linked_list_create();
    
    int a = 10, b = 20;
    linked_list_add_last(list, &a);
    linked_list_add_last(list, &b);
    
    assert(linked_list_size(list) == 2);
    assert(*(int*)linked_list_get_first(list) == 10);
    
    linked_list_destroy(list);
}

void test_linked_list_head_tail(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30};
    linked_list_add_first(list, &values[2]);
    linked_list_add_first(list, &values[1]);
    linked_list_add_first(list, &values[0]);
    
    assert(*(int*)linked_list_get_first(list) == 10);
    assert(*(int*)linked_list_get_last(list) == 30);
    
    linked_list_destroy(list);
}

void test_linked_list_remove(void) {
    LinkedList_t* list = linked_list_create();
    
    int values[] = {10, 20, 30};
    linked_list_add_last(list, &values[0]);
    linked_list_add_last(list, &values[1]);
    linked_list_add_last(list, &values[2]);
    
    void* removed = linked_list_remove_first(list);
    assert(*(int*)removed == 10);
    assert(linked_list_size(list) == 2);
    
    linked_list_destroy(list);
}
```

### 9.2 性能测试

```c
void test_linked_list_performance(void) {
    LinkedList_t* list = linked_list_create();
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 100000; ++i) {
        int* value = malloc(sizeof(int));
        *value = i;
        linked_list_add_last(list, value);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 100K adds\n", end - start);
    
    linked_list_destroy(list);
}
```

### 9.3 边界测试

```c
void test_linked_list_edge_cases(void) {
    LinkedList_t* list = linked_list_create();
    
    // 空链表
    assert(linked_list_is_empty(list));
    assert(linked_list_get_first(list) == NULL);
    assert(linked_list_get_last(list) == NULL);
    
    // 删除空链表
    assert(linked_list_remove_first(list) == NULL);
    assert(linked_list_remove_last(list) == NULL);
    
    // 查找不存在元素
    int target = 100;
    assert(linked_list_find(list, int_comparator, &target) == NULL);
    
    linked_list_destroy(list);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 循环链表：CircularLinkedList
- 双端队列：Deque（基于LinkedList实现）
- LRU缓存：LRUCache（基于LinkedList + HashMap）
- 栈：Stack（基于LinkedList实现）
- 队列：Queue（基于LinkedList实现）

### 10.2 性能优化

- 内存池：频繁创建/销毁节点时使用内存池
- SIMD加速：批量比较操作
- 无锁实现：无锁队列（LockFreeQueue）
