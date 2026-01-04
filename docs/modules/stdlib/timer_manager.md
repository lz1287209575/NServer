# TimerManager 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TimerManager（定时器管理器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Timer（基础定时器）
  - TimerHeap（定时器堆）
  - TimerWheel（时间轮定时器）
  - Mutex（互斥锁）
- **被依赖模块**: 
  - EventLoop（事件循环）
  - AsyncNetwork（异步网络）
  - 所有需要定时功能的模块

### 1.2 设计目标
- 提供统一的定时器管理接口
- 自动选择最优的数据结构（堆或时间轮）
- 支持大量定时器高效管理
- 提供定时器生命周期管理
- 支持定时器分组和查询

### 1.3 核心功能
- 创建和销毁定时器管理器
- 添加和管理定时器
- 定时器触发和回调
- 定时器分组
- 定时器统计和监控
- 定时器清理和维护

## 2. 数据结构设计

### 2.1 TimerManagerStrategy（管理策略）
```c
typedef enum TimerManagerStrategy {
    TIMER_MANAGER_STRATEGY_HEAP,      // 使用堆
    TIMER_MANAGER_STRATEGY_WHEEL,     // 使用时间轮
    TIMER_MANAGER_STRATEGY_AUTO,     // 自动选择
    TIMER_MANAGER_STRATEGY_HYBRID     // 混合策略
} TimerManagerStrategy;
```

### 2.2 TimerManagerConfig（配置）
```c
typedef struct TimerManagerConfig {
    TimerManagerStrategy strategy;    // 管理策略
    int initial_capacity;             // 初始容量
    int64_t tick_ms;                  // 时间轮刻度
    int wheel_size;                   // 时间轮大小
    int max_timers;                   // 最大定时器数
    bool enable_statistics;           // 启用统计
    bool enable_cleanup;              // 启用自动清理
} TimerManagerConfig;
```

### 2.3 TimerManager（定时器管理器）
```c
typedef struct TimerManager {
    TimerManagerConfig config;
    TimerHeap* heap;                 // 定时器堆
    TimerWheel* wheel;               // 时间轮
    HashMap* timer_map;               // 定时器映射
    mutex_t mutex;
    bool is_running;
    thread_t worker_thread;
    int64_t total_timers;
    int64_t active_timers;
    int64_t expired_timers;
} TimerManager;
```

### 2.4 TimerGroup（定时器组）
```c
typedef struct TimerGroup {
    char group_name[64];
    ArrayList* timer_ids;
    mutex_t mutex;
    int64_t create_time;
    int64_t total_timers;
} TimerGroup;
```

### 2.5 TimerManagerStats（统计）
```c
typedef struct TimerManagerStats {
    int64_t total_timers;
    int64_t active_timers;
    int64_t expired_timers;
    int64_t failed_timers;
    double avg_fire_time_ms;
    double max_fire_time_ms;
    int64_t fire_count;
    TimerManagerStrategy strategy;
} TimerManagerStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 创建定时器管理器
int timer_manager_init(TimerManager* manager, TimerManagerConfig* config);

// 销毁定时器管理器
int timer_manager_destroy(TimerManager* manager);

// 启动管理器
int timer_manager_start(TimerManager* manager);

// 停止管理器
int timer_manager_stop(TimerManager* manager);
```

### 3.2 定时器管理
```c
// 添加定时器
timer_id_t timer_manager_add(TimerManager* manager, TimerConfig* config,
                               timer_callback_t callback, void* user_data);

// 移除定时器
int timer_manager_remove(TimerManager* manager, timer_id_t timer_id);

// 查找定时器
Timer* timer_manager_find(TimerManager* manager, timer_id_t timer_id);

// 检查定时器是否存在
bool timer_manager_contains(TimerManager* manager, timer_id_t timer_id);
```

### 3.3 定时器控制
```c
// 启动定时器
int timer_manager_start_timer(TimerManager* manager, timer_id_t timer_id);

// 停止定时器
int timer_manager_stop_timer(TimerManager* manager, timer_id_t timer_id);

// 暂停定时器
int timer_manager_pause_timer(TimerManager* manager, timer_id_t timer_id);

// 恢复定时器
int timer_manager_resume_timer(TimerManager* manager, timer_id_t timer_id);

// 重置定时器
int timer_manager_reset_timer(TimerManager* manager, timer_id_t timer_id);
```

### 3.4 定时器组管理
```c
// 创建定时器组
int timer_manager_create_group(TimerManager* manager, const char* group_name);

// 销毁定时器组
int timer_manager_destroy_group(TimerManager* manager, const char* group_name);

// 添加定时器到组
int timer_manager_add_to_group(TimerManager* manager, timer_id_t timer_id,
                                const char* group_name);

// 从组移除定时器
int timer_manager_remove_from_group(TimerManager* manager, timer_id_t timer_id,
                                     const char* group_name);

// 获取组内所有定时器
int timer_manager_get_group_timers(TimerManager* manager, const char* group_name,
                                    timer_id_t* timer_ids, int max_count);

// 停止组内所有定时器
int timer_manager_stop_group(TimerManager* manager, const char* group_name);
```

### 3.5 查询和统计
```c
// 获取活跃定时器数量
int64_t timer_manager_get_active_count(TimerManager* manager);

// 获取所有定时器
int timer_manager_get_all_timers(TimerManager* manager, timer_id_t* timer_ids,
                                   int max_count);

// 获取即将到期的定时器
int timer_manager_get_upcoming(TimerManager* manager, timer_id_t* timer_ids,
                                 int max_count, int64_t within_ms);

// 获取统计信息
int timer_manager_get_stats(TimerManager* manager, TimerManagerStats* stats);

// 重置统计信息
int timer_manager_reset_stats(TimerManager* manager);

// 获取策略
TimerManagerStrategy timer_manager_get_strategy(TimerManager* manager);
```

### 3.6 清理和维护
```c
// 清理过期定时器
int timer_manager_cleanup_expired(TimerManager* manager);

// 清理已完成定时器
int timer_manager_cleanup_completed(TimerManager* manager);

// 清理组
int timer_manager_cleanup_groups(TimerManager* manager);
```

## 4. 架构设计

### 4.1 定时器管理器架构图
```
┌─────────────────────────────────────────────────────────┐
│                  TimerManager Module                     │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Manager                         │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Configuration                           │        │
│  │  • Strategy Selection                       │        │
│  │  • Timer Registry (HashMap)                │        │
│  │  • Group Manager                           │        │
│  │  • Statistics                              │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ manages                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Backend                          │        │
│  ├─────────────────────────────────────────────┤        │
│  │  ┌─────────────────┐  ┌─────────────────┐ │        │
│  │  │  TimerHeap      │  │  TimerWheel     │ │        │
│  │  │  (适合少量      │  │  (适合大量      │ │        │
│  │  │   精确定时)      │  │   短周期定时器)   │ │        │
│  │  └─────────────────┘  └─────────────────┘ │        │
│  │                                               │        │
│  │  Strategy: AUTO (根据数量自动选择)          │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ contains                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Registry                        │        │
│  │  (HashMap: timer_id ─▶ Timer)               │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ organizes                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Groups                           │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Group "network": [Timer1, Timer2, ...]      │        │
│  │  Group "game":    [Timer3, Timer4, ...]      │        │
│  │  ...                                         │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ tracked by                                  │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Worker Thread                          │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Process Expired Timers                    │        │
│  │  • Trigger Callbacks                         │        │
│  │  • Update Statistics                        │        │
│  │  • Cleanup Completed Timers                  │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Timer (Timer Object)                                │
│  • TimerHeap (Heap Backend)                            │
│  • TimerWheel (Wheel Backend)                          │
│  • HashMap (Timer Registry)                            │
│  • ArrayList (Group Timers)                            │
│  • Mutex (Synchronization)                             │
│  • Thread (Worker Thread)                              │
└─────────────────────────────────────────────────────────┘
```

### 4.2 添加定时器流程图
```
timer_manager_add(config, callback, user_data)
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Select Strategy   │
│  (AUTO / HEAP/... ) │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create Timer       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Add to Backend     │
│  (Heap or Wheel)    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Register in Map   │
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
    Return timer_id
```

### 4.3 定时器触发流程图
```
Worker Thread Loop
         │
         ▼
┌──────────────────────┐
│  Get Expired        │
│  Timers             │
└──────────────────────┘
         │
         │ has expired?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  For Each Timer:   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Call Callback     │
│  (outside lock)     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Timer State │
│  • If Recurring:     │
│    - Reschedule    │
│  • If Oneshot:      │
│    - Remove        │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Stats       │
│  (expired_timers++)  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex      │
└──────────────────────┘
         │
         ▼
    Loop
```

## 5. 实现细节

### 5.1 策略选择
- AUTO模式: 根据定时器数量自动选择
- 定时器数 < 100: 使用TimerHeap
- 定时器数 >= 100: 使用TimerWheel
- HYBRID模式: 同时使用堆和时间轮

### 5.2 定时器注册
- 使用HashMap注册定时器
- Key: timer_id
- Value: Timer指针
- 支持快速查找和删除

### 5.3 定时器组
- 每个组使用ArrayList存储定时器ID
- 支持组级别的操作（停止、删除）
- 自动清理空组

### 5.4 工作线程
- 独立线程处理过期定时器
- 定期轮询后端（堆或时间轮）
- 批量处理过期定时器

### 5.5 统计信息
- 实时更新统计
- 支持重置统计
- 提供性能分析数据

### 5.6 清理机制
- 自动清理过期定时器
- 自动清理已完成定时器
- 可配置清理间隔

## 6. 使用示例

### 6.1 基础使用
```c
// 初始化管理器
TimerManagerConfig config;
config.strategy = TIMER_MANAGER_STRATEGY_AUTO;
config.initial_capacity = 100;
config.tick_ms = 1;
config.wheel_size = 256;
config.max_timers = 10000;
config.enable_statistics = true;
config.enable_cleanup = true;

TimerManager manager;
timer_manager_init(&manager, &config);

// 启动管理器
timer_manager_start(&manager);

// 创建定时器配置
TimerConfig timer_config;
timer_config.type = TIMER_TYPE_ONESHOT;
timer_config.interval_ms = 5000;
timer_config.initial_delay_ms = 0;

// 添加定时器
timer_id_t timer_id = timer_manager_add(&manager, &timer_config, 
                                         on_timeout, NULL);

// 运行一段时间
sleep(10);

// 停止管理器
timer_manager_stop(&manager);
timer_manager_destroy(&manager);
```

### 6.2 使用定时器组
```c
// 创建定时器组
timer_manager_create_group(&manager, "network");
timer_manager_create_group(&manager, "game");

// 添加定时器到组
timer_id_t timer1 = timer_manager_add(&manager, &config1, callback1, NULL);
timer_manager_add_to_group(&manager, timer1, "network");

timer_id_t timer2 = timer_manager_add(&manager, &config2, callback2, NULL);
timer_manager_add_to_group(&manager, timer2, "game");

// 停止网络组所有定时器
timer_manager_stop_group(&manager, "network");

// 销毁游戏组
timer_manager_destroy_group(&manager, "game");
```

### 6.3 查询即将到期的定时器
```c
// 获取未来1秒内到期的定时器
timer_id_t upcoming_timers[100];
int count = timer_manager_get_upcoming(&manager, upcoming_timers, 
                                       100, 1000); // 1秒内

printf("Upcoming timers: %d\n", count);
for (int i = 0; i < count; i++) {
    Timer* timer = timer_manager_find(&manager, upcoming_timers[i]);
    printf("Timer %ld expires in %ld ms\n", 
           timer->timer_id, timer->next_fire_time - current_time_ms());
}
```

### 6.4 获取统计信息
```c
// 获取统计
TimerManagerStats stats;
timer_manager_get_stats(&manager, &stats);

printf("Timer Manager Statistics:\n");
printf("  Strategy: %d\n", stats.strategy);
printf("  Total Timers: %ld\n", stats.total_timers);
printf("  Active Timers: %ld\n", stats.active_timers);
printf("  Expired Timers: %ld\n", stats.expired_timers);
printf("  Failed Timers: %ld\n", stats.failed_timers);
printf("  Fire Count: %ld\n", stats.fire_count);
printf("  Avg Fire Time: %.2f ms\n", stats.avg_fire_time_ms);
printf("  Max Fire Time: %.2f ms\n", stats.max_fire_time_ms);
```

### 6.5 手动清理
```c
// 清理过期定时器
int cleaned = timer_manager_cleanup_expired(&manager);
printf("Cleaned %d expired timers\n", cleaned);

// 清理已完成定时器
cleaned = timer_manager_cleanup_completed(&manager);
printf("Cleaned %d completed timers\n", cleaned);

// 清理组
timer_manager_cleanup_groups(&manager);
```

## 7. 性能优化

### 7.1 策略选择
- 自动选择最优后端
- 动态调整策略
- 混合模式支持

### 7.2 批量处理
- 批量处理过期定时器
- 减少锁竞争
- 提高吞吐量

### 7.3 内存优化
- 对象池复用
- 预分配内存
- 延迟删除

### 7.4 缓存友好
- 连续内存布局
- 减少缓存未命中

### 7.5 锁优化
- 细粒度锁
- 短临界区
- 读写分离

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 使用Mutex保护临界区
- 原子操作更新统计

### 8.2 锁策略
- 细粒度锁: 各部分独立锁
- 短临界区: 快速完成操作
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `timer_manager_add()` - 线程安全
- `timer_manager_remove()` - 线程安全
- `timer_manager_find()` - 线程安全
- `timer_manager_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和销毁
- 添加和删除定时器
- 定时器组管理
- 统计信息

### 9.2 功能测试
- 策略选择
- 定时器触发
- 组操作

### 9.3 性能测试
- 大量定时器
- 高频操作
- 内存使用

### 9.4 并发测试
- 多线程并发操作
- 锁竞争
- 数据竞争

## 10. 定时器管理器扩展

### 10.1 高级功能
- 支持持久化
- 支持分布式
- 支持优先级

### 10.2 性能优化
- 动态负载均衡
- 自适应策略
- 零拷贝优化

### 10.3 监控和调试
- 实时监控
- 性能分析
- 调试工具

### 10.4 集成
- 与EventLoop集成
- 与任务调度器集成
- 与协程集成

### 10.5 未来特性
- 跨进程定时器
- 定时器依赖
- 条件触发
