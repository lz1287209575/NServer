# TimerWheel 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TimerWheel（时间轮定时器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Timer（基础定时器）
  - Atomic（原子操作）
  - Mutex（互斥锁）
  - LinkedList（双向链表）
- **被依赖模块**: 
  - TimerManager（定时器管理器）
  - EventLoop（事件循环）
  - 需要高性能定时管理的模块

### 1.2 设计目标
- 提供高性能的时间轮定时器实现
- 支持O(1)的添加和删除操作
- 实现分层时间轮（Hierarchical Timing Wheel）
- 适合大量短周期定时器
- 提供高精度定时

### 1.3 核心功能
- 创建和销毁时间轮
- 添加定时器
- 删除定时器
- 时间轮推进
- 查询定时器
- 时间轮统计

## 2. 数据结构设计

### 2.1 TimerWheelConfig（配置）
```c
typedef struct TimerWheelConfig {
    int64_t tick_ms;            // 时间轮刻度（毫秒）
    int wheel_size;             // 时间轮大小
    int max_levels;             // 最大层级数
    const char* name;           // 名称
} TimerWheelConfig;
```

### 2.2 TimerWheelNode（时间轮节点）
```c
typedef struct TimerWheelNode {
    timer_id_t timer_id;        // 定时器ID
    Timer* timer;               // 定时器指针
    int64_t remain_ticks;       // 剩余刻度数
    int level;                  // 当前层级
    int slot_index;             // 槽位索引
    list_node_t list_node;      // 链表节点
} TimerWheelNode;
```

### 2.3 TimerWheelLevel（时间轮层级）
```c
typedef struct TimerWheelLevel {
    list_t* slots;             // 槽位数组
    int size;                   // 槽位数
    int64_t tick_ms;            // 刻度时间
    int current_slot;          // 当前槽位
} TimerWheelLevel;
```

### 2.4 TimerWheel（时间轮）
```c
typedef struct TimerWheel {
    TimerWheelLevel* levels;   // 层级数组
    int level_count;            // 层级数量
    int64_t tick_ms;            // 基础刻度
    int64_t current_ticks;      // 当前刻度
    mutex_t mutex;
    char name[64];
    bool is_running;
    int64_t total_ticks;
    int64_t total_timers;
    int64_t total_expired;
} TimerWheel;
```

### 2.5 TimerWheelStats（统计）
```c
typedef struct TimerWheelStats {
    int level_count;
    int64_t current_ticks;
    int64_t total_ticks;
    int64_t total_timers;
    int64_t total_expired;
    int64_t active_timers;
    int64_t current_level_timers[MAX_WHEEL_LEVELS];
    double avg_expire_time_ms;
} TimerWheelStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 创建时间轮
int timer_wheel_init(TimerWheel* wheel, TimerWheelConfig* config);

// 销毁时间轮
int timer_wheel_destroy(TimerWheel* wheel);

// 清空时间轮
int timer_wheel_clear(TimerWheel* wheel);

// 重置时间轮
int timer_wheel_reset(TimerWheel* wheel);
```

### 3.2 添加和删除
```c
// 添加定时器
int timer_wheel_add(TimerWheel* wheel, Timer* timer, int64_t delay_ms);

// 删除定时器
int timer_wheel_remove(TimerWheel* wheel, timer_id_t timer_id);

// 删除定时器（按节点）
int timer_wheel_remove_node(TimerWheel* wheel, TimerWheelNode* node);
```

### 3.3 时间轮推进
```c
// 推进时间轮一个刻度
int timer_wheel_tick(TimerWheel* wheel);

// 推进时间轮多个刻度
int timer_wheel_tick_n(TimerWheel* wheel, int64_t n);

// 推进时间轮到指定时间
int timer_wheel_advance_to(TimerWheel* wheel, int64_t target_ticks);
```

### 3.4 查询操作
```c
// 查询定时器
Timer* timer_wheel_find(TimerWheel* wheel, timer_id_t timer_id);

// 查询定时器节点
TimerWheelNode* timer_wheel_find_node(TimerWheel* wheel, timer_id_t timer_id);

// 检查定时器是否存在
bool timer_wheel_contains(TimerWheel* wheel, timer_id_t timer_id);

// 获取当前刻度
int64_t timer_wheel_get_current_ticks(TimerWheel* wheel);
```

### 3.5 过期处理
```c
// 获取过期定时器
int timer_wheel_get_expired(TimerWheel* wheel, Timer** timers, int max_count);

// 获取过期定时器数量
int timer_wheel_get_expired_count(TimerWheel* wheel);
```

### 3.6 统计和查询
```c
// 获取统计信息
int timer_wheel_get_stats(TimerWheel* wheel, TimerWheelStats* stats);

// 重置统计信息
int timer_wheel_reset_stats(TimerWheel* wheel);

// 获取层级信息
int timer_wheel_get_level_info(TimerWheel* wheel, int level, 
                                 int* size, int64_t* tick_ms, int* current_slot);

// 获取活跃定时器数量
int64_t timer_wheel_get_active_count(TimerWheel* wheel);

// 检查时间轮是否为空
bool timer_wheel_is_empty(TimerWheel* wheel);
```

## 4. 架构设计

### 4.1 时间轮架构图
```
┌─────────────────────────────────────────────────────────┐
│                  TimerWheel Module                       │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Hierarchical Timer Wheel             │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Level 0: [slot 0][slot 1]...[slot 255]     │        │
│  │  Level 1: [slot 0][slot 1]...[slot 63]      │        │
│  │  Level 2: [slot 0][slot 1]...[slot 63]      │        │
│  │  Level 3: [slot 0][slot 1]...[slot 63]      │        │
│  │  ...                                         │        │
│  │  • Level 0: 1ms per tick (256 slots)        │        │
│  │  • Level 1: 256ms per tick (64 slots)       │        │
│  │  • Level 2: 16.384s per tick (64 slots)     │        │
│  │  • Level 3: 1,048.576s per tick (64 slots)  │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ contains                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Slot Contents                         │        │
│  │  (Linked List of Timer Nodes)              │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Slot N:                                    │        │
│  │    ┌──────────────────────────────────────┐ │        │
│  │    │ Timer Node A ──▶ Timer Node B ──▶ ... │ │        │
│  │    └──────────────────────────────────────┘ │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Operations                            │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Add / Remove Timer                         │        │
│  │  Tick (Advance Time)                        │        │
│  │  Get Expired Timers                         │        │
│  │  Find Timer                                │        │
│  │  Cascade Timers to Lower Level               │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ tracked by                                  │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Statistics                              │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Current Ticks                            │        │
│  │  • Total Ticks                              │        │
│  │  • Total Timers                             │        │
│  │  • Total Expired                            │        │
│  │  • Active Timers                            │        │
│  │  • Avg Expire Time                          │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Timer (Timer Object)                                │
│  • LinkedList (Slot Lists)                              │
│  • Atomic (Atomic Operations)                          │
│  • Mutex (Synchronization)                            │
│  • MemoryAllocator (Memory Management)                │
└─────────────────────────────────────────────────────────┘
```

### 4.2 添加定时器流程图
```
timer_wheel_add(timer, delay_ms)
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Calculate Delay    │
│  in Ticks           │
│  (delay_ms / tick_ms)│
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Find Appropriate   │
│  Level and Slot     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create Timer      │
│  Node               │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Add to Slot List   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (total_timers++)    │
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

### 4.3 时间轮推进流程图
```
timer_wheel_tick()
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Increment Current   │
│  Ticks               │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Get Current Slot    │
│  (Level 0)           │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Process All        │
│  Timers in Slot      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  For Each Timer:    │
│  • If Level 0: Fire │
│  • Else: Cascade    │
│    to Lower Level    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check if Slot      │
│  Wrapped Around     │
└──────────────────────┘
         │
         │ wrapped?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Cascade Timers     │
│  from Higher Levels │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (total_ticks++)     │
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

## 5. 实现细节

### 5.1 分层时间轮
- 多层级设计，类似时钟
- Level 0: 1ms刻度，256个槽位
- Level 1: 256ms刻度，64个槽位
- Level 2: 16.384s刻度，64个槽位
- Level 3+: 更长周期

### 5.2 添加定时器
- 计算延迟的刻度数
- 找到合适的层级和槽位
- 将定时器节点添加到槽位链表
- 时间复杂度: O(1)

### 5.3 删除定时器
- 查找定时器节点
- 从链表中移除
- 释放节点内存
- 时间复杂度: O(n) 链表查找

### 5.4 时间轮推进
- 每次tick推进一个槽位
- 处理当前槽位的所有定时器
- 层级0定时器触发
- 高层级定时器下移到低层级
- 时间复杂度: O(m) m为槽数

### 5.5 定时器触发
- 从槽位链表中取出定时器
- 调用定时器回调
- 循环定时器重新添加
- 单次定时器删除

### 5.6 层级级联
- 当低层级轮转时
- 将高层级定时器下移
- 重新计算剩余刻度
- 插入到正确的槽位

## 6. 使用示例

### 6.1 基础使用
```c
// 初始化时间轮
TimerWheelConfig config;
config.tick_ms = 1;          // 1ms刻度
config.wheel_size = 256;    // 256个槽位
config.max_levels = 4;      // 4个层级
config.name = "timer_wheel";

TimerWheel wheel;
timer_wheel_init(&wheel, &config);

// 创建定时器
Timer* timer1 = create_timer(1000);   // 1秒后触发
Timer* timer2 = create_timer(5000);   // 5秒后触发
Timer* timer3 = create_timer(10000);  // 10秒后触发

// 添加到时间轮
timer_wheel_add(&wheel, timer1, 1000);
timer_wheel_add(&wheel, timer2, 5000);
timer_wheel_add(&wheel, timer3, 10000);

// 时间轮循环
while (running) {
    // 推进时间轮（1ms）
    timer_wheel_tick(&wheel);
    
    // 处理过期定时器
    Timer* expired_timers[100];
    int count = timer_wheel_get_expired(&wheel, expired_timers, 100);
    
    for (int i = 0; i < count; i++) {
        process_expired_timer(expired_timers[i]);
    }
    
    // 休眠1ms
    sleep_ms(1);
}

// 清理
timer_wheel_destroy(&wheel);
```

### 6.2 循环定时器
```c
// 循环定时器回调
void on_periodic(void* user_data) {
    printf("Periodic timer fired\n");
}

// 创建循环定时器
Timer* periodic_timer = create_timer(100);
periodic_timer->type = TIMER_TYPE_RECURRING;
periodic_timer->interval_ms = 100;
periodic_timer->callback = on_periodic;

// 添加到时间轮
timer_wheel_add(&wheel, periodic_timer, 100);

// 时间轮循环
while (running) {
    timer_wheel_tick(&wheel);
    
    // 处理过期定时器
    Timer* expired_timers[100];
    int count = timer_wheel_get_expired(&wheel, expired_timers, 100);
    
    for (int i = 0; i < count; i++) {
        Timer* timer = expired_timers[i];
        
        // 调用回调
        if (timer->callback) {
            timer->callback(timer->user_data);
        }
        
        // 循环定时器重新添加
        if (timer->type == TIMER_TYPE_RECURRING) {
            timer_wheel_add(&wheel, timer, timer->interval_ms);
        }
    }
    
    sleep_ms(1);
}
```

### 6.3 删除定时器
```c
// 添加定时器
Timer* timer = create_timer(5000);
timer_wheel_add(&wheel, timer, 5000);

// 删除定时器
timer_wheel_remove(&wheel, timer->timer_id);

// 检查是否删除成功
if (!timer_wheel_contains(&wheel, timer->timer_id)) {
    printf("Timer removed successfully\n");
}
```

### 6.4 批量处理过期定时器
```c
// 获取所有过期定时器
Timer* expired_timers[MAX_TIMERS];
int count = timer_wheel_get_expired(&wheel, expired_timers, MAX_TIMERS);

printf("Expired timers: %d\n", count);

for (int i = 0; i < count; i++) {
    Timer* timer = expired_timers[i];
    
    printf("Timer %ld expired\n", timer->timer_id);
    
    // 处理定时器
    if (timer->callback) {
        timer->callback(timer->user_data);
    }
    
    // 循环定时器重新添加
    if (timer->type == TIMER_TYPE_RECURRING) {
        timer_wheel_add(&wheel, timer, timer->interval_ms);
    }
}
```

### 6.5 获取统计信息
```c
// 获取统计
TimerWheelStats stats;
timer_wheel_get_stats(&wheel, &stats);

printf("Timer Wheel Statistics:\n");
printf("  Level Count: %d\n", stats.level_count);
printf("  Current Ticks: %ld\n", stats.current_ticks);
printf("  Total Ticks: %ld\n", stats.total_ticks);
printf("  Total Timers: %ld\n", stats.total_timers);
printf("  Total Expired: %ld\n", stats.total_expired);
printf("  Active Timers: %ld\n", stats.active_timers);
printf("  Avg Expire Time: %.2f ms\n", stats.avg_expire_time_ms);

for (int i = 0; i < stats.level_count; i++) {
    printf("  Level %d Active: %ld\n", i, stats.current_level_timers[i]);
}
```

## 7. 性能优化

### 7.1 时间复杂度
- 添加: O(1)
- 删除: O(n) 链表查找
- 推进: O(m) m为槽数
- 查询: O(n)

### 7.2 空间复杂度
- O(L * S) L为层级数，S为槽数
- 每个定时器一个节点

### 7.3 内存优化
- 链表节点使用对象池
- 预分配槽位数组
- 减少内存分配

### 7.4 缓存友好
- 槽位数组连续内存
- 提高缓存命中率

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
- `timer_wheel_add()` - 线程安全
- `timer_wheel_remove()` - 线程安全
- `timer_wheel_tick()` - 线程安全
- `timer_wheel_get_expired()` - 线程安全
- `timer_wheel_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和销毁
- 添加和删除
- 时间轮推进
- 过期处理
- 统计信息

### 9.2 功能测试
- 定时精度测试
- 层级级联测试
- 边界条件测试

### 9.3 性能测试
- 大量定时器
- 高频tick
- 内存使用

### 9.4 并发测试
- 多线程并发操作
- 锁竞争
- 数据竞争

## 10. 时间轮扩展

### 10.1 高级功能
- 动态层级调整
- 自适应刻度
- 优先级支持

### 10.2 性能优化
- Hash表加速查找
- 多级哈希轮
- 并行推进

### 10.3 监控和调试
- 实时监控
- 性能分析
- 调试工具

### 10.4 集成
- 与TimerManager集成
- 与EventLoop集成
- 与任务调度器集成

### 10.5 未来特性
- 分布式时间轮
- 持久化定时器
- 容错机制
