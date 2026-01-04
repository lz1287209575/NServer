# TimerHeap 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TimerHeap（定时器堆）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Timer（基础定时器）
  - Atomic（原子操作）
  - Mutex（互斥锁）
- **被依赖模块**: 
  - TimerManager（定时器管理器）
  - EventLoop（事件循环）
  - 需要管理大量定时器的模块

### 1.2 设计目标
- 提供高效的定时器管理结构
- 使用最小堆实现
- 支持动态添加和删除定时器
- 提供O(log n)的操作复杂度
- 支持最近定时器快速查询

### 1.3 核心功能
- 创建和销毁定时器堆
- 添加定时器
- 删除定时器
- 更新定时器
- 查询最近的定时器
- 弹出最近的定时器
- 定时器堆统计

## 2. 数据结构设计

### 2.1 TimerNode（定时器节点）
```c
typedef struct TimerNode {
    timer_id_t timer_id;    // 定时器ID
    int64_t expire_time;   // 过期时间
    Timer* timer;          // 定时器指针
    int heap_index;        // 堆索引
} TimerNode;
```

### 2.2 TimerHeap（定时器堆）
```c
typedef struct TimerHeap {
    TimerNode** nodes;     // 节点指针数组
    int capacity;          // 容量
    int size;              // 当前大小
    mutex_t mutex;
    char name[64];
    int64_t total_operations;
    int64_t heapify_count;
} TimerHeap;
```

### 2.3 TimerHeapConfig（配置）
```c
typedef struct TimerHeapConfig {
    int initial_capacity;  // 初始容量
    const char* name;      // 堆名称
} TimerHeapConfig;
```

### 2.4 TimerHeapStats（统计）
```c
typedef struct TimerHeapStats {
    int size;              // 当前大小
    int capacity;          // 当前容量
    int64_t total_operations;
    int64_t add_count;
    int64_t remove_count;
    int64_t update_count;
    int64_t peek_count;
    int64_t pop_count;
    int64_t heapify_count;
    double avg_heapify_time_ms;
} TimerHeapStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 创建定时器堆
int timer_heap_init(TimerHeap* heap, TimerHeapConfig* config);

// 销毁定时器堆
int timer_heap_destroy(TimerHeap* heap);

// 清空定时器堆
int timer_heap_clear(TimerHeap* heap);

// 重新调整容量
int timer_heap_resize(TimerHeap* heap, int new_capacity);
```

### 3.2 添加和删除
```c
// 添加定时器
int timer_heap_add(TimerHeap* heap, Timer* timer);

// 添加定时器（带过期时间）
int timer_heap_add_with_time(TimerHeap* heap, Timer* timer, int64_t expire_time);

// 删除定时器
int timer_heap_remove(TimerHeap* heap, timer_id_t timer_id);

// 删除定时器（按节点索引）
int timer_heap_remove_at(TimerHeap* heap, int index);
```

### 3.3 查询操作
```c
// 查询最近的定时器
Timer* timer_heap_peek(TimerHeap* heap);

// 查询最近的过期时间
int64_t timer_heap_peek_time(TimerHeap* heap);

// 查询定时器节点
TimerNode* timer_heap_find(TimerHeap* heap, timer_id_t timer_id);

// 检查定时器是否存在
bool timer_heap_contains(TimerHeap* heap, timer_id_t timer_id);

// 检查堆是否为空
bool timer_heap_is_empty(TimerHeap* heap);
```

### 3.4 弹出操作
```c
// 弹出最近的定时器
Timer* timer_heap_pop(TimerHeap* heap);

// 弹出所有已过期的定时器
int timer_heap_pop_expired(TimerHeap* heap, Timer** timers, int max_count);

// 弹出所有定时器
int timer_heap_pop_all(TimerHeap* heap, Timer** timers, int max_count);
```

### 3.5 更新操作
```c
// 更新定时器过期时间
int timer_heap_update(TimerHeap* heap, timer_id_t timer_id, int64_t new_expire_time);

// 更新定时器节点
int timer_heap_update_node(TimerHeap* heap, TimerNode* node, int64_t new_expire_time);

// 调整定时器位置
int timer_heap_sift_up(TimerHeap* heap, int index);

// 下沉定时器位置
int timer_heap_sift_down(TimerHeap* heap, int index);
```

### 3.6 统计和查询
```c
// 获取堆大小
int timer_heap_size(TimerHeap* heap);

// 获取堆容量
int timer_heap_capacity(TimerHeap* heap);

// 获取统计信息
int timer_heap_get_stats(TimerHeap* heap, TimerHeapStats* stats);

// 重置统计信息
int timer_heap_reset_stats(TimerHeap* heap);

// 获取名称
const char* timer_heap_get_name(TimerHeap* heap);
```

## 4. 架构设计

### 4.1 定时器堆架构图
```
┌─────────────────────────────────────────────────────────┐
│                  TimerHeap Module                       │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       TimerHeap (Min Heap)                  │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Nodes Array                              │        │
│  │  • Size / Capacity                          │        │
│  │  • Mutex                                    │        │
│  │  • Statistics                              │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ contains                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Nodes (Min Heap)                │        │
│  ├─────────────────────────────────────────────┤        │
│  │              [0]                             │        │
│  │          Min Expire Time                    │        │
│  │              │                               │        │
│  │        ┌─────┴─────┐                        │        │
│  │      [1]         [2]                        │        │
│  │    Timer A      Timer B                     │        │
│  │       │           │                         │        │
│  │   ┌───┴───┐   ┌───┴───┐                    │        │
│  │  [3]    [4] [5]    [6]                     │        │
│  │Timer C Timer D Timer E Timer F              │        │
│  │  ...                                      │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Heap Operations                       │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Add (Sift Up)                             │        │
│  │  Remove (Sift Down)                        │        │
│  │  Update (Sift Up/Down)                     │        │
│  │  Peek (Root)                                │        │
│  │  Pop (Root + Sift Down)                    │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ tracked by                                  │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Statistics                              │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Size / Capacity                           │        │
│  │  • Total Operations                         │        │
│  │  • Add / Remove Count                       │        │
│  │  • Heapify Count                            │        │
│  │  • Avg Heapify Time                         │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Timer (Timer Object)                                │
│  • Atomic (Atomic Operations)                          │
│  • Mutex (Synchronization)                            │
│  • MemoryAllocator (Memory Management)                │
└─────────────────────────────────────────────────────────┘
```

### 4.2 添加流程图
```
timer_heap_add(timer)
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Capacity     │
│  (need resize?)      │
└──────────────────────┘
         │
         │ need resize?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Resize Array       │
│  (double size)       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create Node       │
│  (timer_id, time)   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Add to End         │
│  (size++)            │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Sift Up            │
│  (heapify up)        │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (add_count++)       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Return 0
```

### 4.3 弹出流程图
```
timer_heap_pop()
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Empty        │
│  (size > 0)          │
└──────────────────────┘
         │
         │ not empty?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Save Root Node    │
│  (min expire time)  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Move Last to Root │
│  (size--)            │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Sift Down Root    │
│  (heapify down)      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (pop_count++)       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Return Timer
```

## 5. 实现细节

### 5.1 最小堆实现
- 使用数组实现最小堆
- 父节点索引: (i-1)/2
- 左子节点: 2*i+1
- 右子节点: 2*i+2
- 堆性质: parent <= children

### 5.2 上浮操作（Sift Up）
- 从叶子节点开始
- 与父节点比较
- 如果更小则交换
- 直到根节点或满足堆性质
- 时间复杂度: O(log n)

### 5.3 下沉操作（Sift Down）
- 从根节点开始
- 与最小子节点比较
- 如果更大则交换
- 直到叶子节点或满足堆性质
- 时间复杂度: O(log n)

### 5.4 动态扩容
- 初始容量可配置
- 空间不足时自动扩容
- 扩容策略: double
- 支持手动调整容量

### 5.5 定时器查找
- 使用HashMap辅助查找
- TimerNode包含heap_index
- 快速定位和更新

### 5.6 内存管理
- 节点指针数组动态分配
- Timer对象外部管理
- 支持ArenaAllocator

## 6. 使用示例

### 6.1 基础使用
```c
// 初始化定时器堆
TimerHeapConfig config;
config.initial_capacity = 100;
config.name = "timer_heap";

TimerHeap heap;
timer_heap_init(&heap, &config);

// 添加定时器
Timer* timer1 = create_timer(1000);  // 1秒后过期
Timer* timer2 = create_timer(2000);  // 2秒后过期
Timer* timer3 = create_timer(500);   // 0.5秒后过期

timer_heap_add(&heap, timer1);
timer_heap_add(&heap, timer2);
timer_heap_add(&heap, timer3);

// 查询最近的定时器
Timer* next = timer_heap_peek(&heap);
printf("Next timer expires in %ld ms\n", next->expire_time);

// 弹出最近的定时器
Timer* expired = timer_heap_pop(&heap);
printf("Expired timer: %ld\n", expired->timer_id);

// 清理
timer_heap_destroy(&heap);
```

### 6.2 弹出过期定时器
```c
// 弹出所有已过期的定时器
Timer* expired_timers[100];
int count = timer_heap_pop_expired(&heap, expired_timers, 100);

printf("Expired timers: %d\n", count);
for (int i = 0; i < count; i++) {
    Timer* timer = expired_timers[i];
    // 处理过期定时器
    process_expired_timer(timer);
}
```

### 6.3 更新定时器
```c
// 添加定时器
Timer* timer = create_timer(1000);
timer_heap_add(&heap, timer);

// 更新过期时间
timer_heap_update(&heap, timer->timer_id, 2000);

// 再次更新
timer_heap_update(&heap, timer->timer_id, 1500);
```

### 6.4 遍历所有定时器
```c
// 注意：这不保证顺序，只是为了示例
int size = timer_heap_size(&heap);
for (int i = 0; i < size; i++) {
    TimerNode* node = heap.nodes[i];
    printf("Timer %ld expires in %ld ms\n", 
           node->timer_id, node->expire_time);
}
```

### 6.5 获取统计信息
```c
// 获取统计
TimerHeapStats stats;
timer_heap_get_stats(&heap, &stats);

printf("Timer Heap Statistics:\n");
printf("  Size: %d\n", stats.size);
printf("  Capacity: %d\n", stats.capacity);
printf("  Total Operations: %ld\n", stats.total_operations);
printf("  Add Count: %ld\n", stats.add_count);
printf("  Remove Count: %ld\n", stats.remove_count);
printf("  Update Count: %ld\n", stats.update_count);
printf("  Peek Count: %ld\n", stats.peek_count);
printf("  Pop Count: %ld\n", stats.pop_count);
printf("  Heapify Count: %ld\n", stats.heapify_count);
printf("  Avg Heapify Time: %.2f ms\n", stats.avg_heapify_time_ms);
```

## 7. 性能优化

### 7.1 快速查找
- 使用HashMap辅助
- TimerNode存储heap_index
- O(1)查找复杂度

### 7.2 减少内存分配
- 预分配节点数组
- 动态扩容
- 避免频繁分配

### 7.3 缓存友好
- 连续内存布局
- 减少缓存未命中
- 局部性优化

### 7.4 批量操作
- 批量弹出
- 批量更新
- 减少锁竞争

### 7.5 锁优化
- 细粒度锁
- 短临界区
- 快速操作

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 使用Mutex保护临界区
- 原子操作更新统计

### 8.2 锁策略
- 细粒度锁: 只在必要时加锁
- 短临界区: 快速完成操作
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `timer_heap_add()` - 线程安全
- `timer_heap_remove()` - 线程安全
- `timer_heap_update()` - 线程安全
- `timer_heap_peek()` - 线程安全
- `timer_heap_pop()` - 线程安全
- `timer_heap_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和销毁
- 添加和删除
- 查询操作
- 弹出操作
- 更新操作
- 统计信息

### 9.2 功能测试
- 堆性质验证
- 顺序测试
- 边界条件

### 9.3 性能测试
- 大量定时器
- 高频操作
- 内存使用

### 9.4 并发测试
- 多线程并发操作
- 锁竞争
- 数据竞争

## 10. 定时器堆扩展

### 10.1 高级功能
- 支持批量操作
- 支持优先级
- 支持懒惰删除

### 10.2 性能优化
- Fibonacci堆
- 配对堆
- 左偏堆

### 10.3 监控和调试
- 实时监控
- 性能分析
- 调试工具

### 10.4 集成
- 与TimerManager集成
- 与EventLoop集成
- 与任务调度器集成

### 10.5 未来特性
- 分布式定时器堆
- 持久化定时器
- 容错机制
