# RecurringTimer 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: RecurringTimer（循环定时器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Timer（基础定时器）
  - Atomic（原子操作）
- **被依赖模块**: 
  - TimerManager（定时器管理器）
  - 需要循环定时功能的模块

### 1.2 设计目标
- 提供专门的循环定时器实现
- 支持固定间隔和弹性间隔
- 支持触发次数限制
- 提供跳过机制
- 支持循环定时器暂停和恢复

### 1.3 核心功能
- 创建和销毁循环定时器
- 设置固定间隔或弹性间隔
- 设置最大触发次数
- 暂停和恢复定时器
- 跳过下一次触发
- 查询剩余触发次数

## 2. 数据结构设计

### 2.1 RecurringTimerType（循环类型）
```c
typedef enum RecurringTimerType {
    RECURRING_FIXED,          // 固定间隔
    RECURRING_FLEXIBLE,       // 弹性间隔
    RECURRING_DRIFT           // 允许漂移
} RecurringTimerType;
```

### 2.2 RecurringTimerConfig（配置）
```c
typedef struct RecurringTimerConfig {
    RecurringTimerType type;  // 循环类型
    int64_t interval_ms;      // 基础间隔
    int64_t min_interval_ms;  // 最小间隔（弹性）
    int64_t max_interval_ms;  // 最大间隔（弹性）
    int max_fire_count;       // 最大触发次数（0=无限）
    bool skip_on_lag;        // 滞后时跳过
} RecurringTimerConfig;
```

### 2.3 RecurringTimer（循环定时器）
```c
typedef struct RecurringTimer {
    Timer base_timer;         // 基础定时器
    RecurringTimerType type;
    int64_t interval_ms;
    int64_t min_interval_ms;
    int64_t max_interval_ms;
    int max_fire_count;
    int fire_count;
    int64_t last_fire_time;
    int64_t next_fire_time;
    bool is_paused;
    bool skip_next;
    mutex_t mutex;
} RecurringTimer;
```

### 2.4 RecurringTimerStats（统计）
```c
typedef struct RecurringTimerStats {
    RecurringTimerType type;
    int fire_count;
    int max_fire_count;
    int remaining_fires;
    int64_t interval_ms;
    int64_t actual_interval_ms;
    int64_t last_fire_time;
    int64_t next_fire_time;
    bool is_paused;
    bool skip_next;
} RecurringTimerStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 创建循环定时器
timer_id_t recurring_timer_create(RecurringTimerConfig* config);

// 销毁循环定时器
int recurring_timer_destroy(timer_id_t timer_id);

// 初始化循环定时器
int recurring_timer_init(RecurringTimer* timer, RecurringTimerConfig* config);

// 清理循环定时器
int recurring_timer_cleanup(RecurringTimer* timer);
```

### 3.2 控制操作
```c
// 启动循环定时器
int recurring_timer_start(timer_id_t timer_id);

// 停止循环定时器
int recurring_timer_stop(timer_id_t timer_id);

// 暂停循环定时器
int recurring_timer_pause(timer_id_t timer_id);

// 恢复循环定时器
int recurring_timer_resume(timer_id_t timer_id);

// 重置循环定时器
int recurring_timer_reset(timer_id_t timer_id);
```

### 3.3 触发控制
```c
// 跳过下一次触发
int recurring_timer_skip_next(timer_id_t timer_id);

// 设置最大触发次数
int recurring_timer_set_max_fires(timer_id_t timer_id, int max_count);

// 重置触发计数
int recurring_timer_reset_fire_count(timer_id_t timer_id);

// 修改间隔
int recurring_timer_set_interval(timer_id_t timer_id, int64_t interval_ms);
```

### 3.4 查询操作
```c
// 获取触发次数
int recurring_timer_get_fire_count(timer_id_t timer_id);

// 获取剩余触发次数
int recurring_timer_get_remaining_fires(timer_id_t timer_id);

// 获取下一次触发时间
int64_t recurring_timer_get_next_fire_time(timer_id_t timer_id);

// 检查是否暂停
bool recurring_timer_is_paused(timer_id_t timer_id);

// 检查是否完成
bool recurring_timer_is_completed(timer_id_t timer_id);
```

### 3.5 统计信息
```c
// 获取统计信息
int recurring_timer_get_stats(timer_id_t timer_id, RecurringTimerStats* stats);

// 获取实际间隔
int64_t recurring_timer_get_actual_interval(timer_id_t timer_id);

// 获取平均间隔
double recurring_timer_get_avg_interval(timer_id_t timer_id);
```

## 4. 架构设计

### 4.1 循环定时器架构图
```
┌─────────────────────────────────────────────────────────┐
│                RecurringTimer Module                   │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       RecurringTimer                        │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Base Timer (Timer)                         │        │
│  │  • Type (Fixed/Flexible/Drift)              │        │
│  │  • Interval / Min / Max Interval            │        │
│  │  • Max Fire Count                          │        │
│  │  • Fire Count                              │        │
│  │  • Last Fire Time                          │        │
│  │  • Next Fire Time                          │        │
│  │  • Is Paused                               │        │
│  │  • Skip Next                               │        │
│  │  • Mutex                                   │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Operations                             │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Start / Stop / Pause / Resume               │        │
│  │  Skip Next                                  │        │
│  │  Set Max Fires                             │        │
│  │  Set Interval                               │        │
│  │  Reset                                      │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ based on                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Scheduling Strategy                   │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Fixed:                                     │        │
│  │    next_fire = last_fire + interval          │        │
│  │                                             │        │
│  │  Flexible:                                  │        │
│  │    next_fire = last_fire +                 │        │
│  │                 random(min, max)           │        │
│  │                                             │        │
│  │  Drift:                                     │        │
│  │    next_fire = current_time + interval      │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ triggers                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Callback                              │        │
│  │  user_callback(user_data)                  │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Timer (Base Timer)                                 │
│  • Atomic (Atomic Operations)                          │
│  • Mutex (Synchronization)                             │
└─────────────────────────────────────────────────────────┘
```

### 4.2 触发流程图
```
RecurringTimer Fire
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Skip Flag    │
│  (skip_next?)       │
└──────────────────────┘
         │
         │ skip?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Reset Skip Flag  │
│  Calculate Next   │
│  Fire Time         │
└──────────────────────┘
         │
         ▼
    Return (Skip)
         │
         │ no skip
         ▼
      ┌──┴──┐
      │ No  │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Check Max Fires   │
│  (reached?)         │
└──────────────────────┘
         │
         │ reached?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Stop Timer       │
└──────────────────────┘
         │
         ▼
    Return (Completed)
         │
         │ not reached
         ▼
      ┌──┴──┐
      │ No  │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Increment Fire    │
│  Count              │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Save Last Fire   │
│  Time               │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Invoke Callback   │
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
│  Calculate Next    │
│  Fire Time          │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Release Mutex     │
└──────────────────────┘
         │
         ▼
    Return (Continue)
```

## 5. 实现细节

### 5.1 固定间隔
- 固定时间间隔
- 可能有累积漂移
- 适合精确周期任务

### 5.2 弹性间隔
- 随机间隔范围
- 避免同步
- 适合防抖和去重

### 5.3 漂移容忍
- 每次基于当前时间
- 避免累积漂移
- 适合长时间运行

### 5.4 跳过机制
- 标记跳过标志
- 下次触发时检查
- 立即计算下次时间

### 5.5 次数限制
- 记录触发次数
- 达到上限自动停止
- 支持重置计数

## 6. 使用示例

### 6.1 固定间隔循环定时器
```c
// 配置
RecurringTimerConfig config;
config.type = RECURRING_FIXED;
config.interval_ms = 1000;  // 每秒
config.max_fire_count = 0;  // 无限次
config.skip_on_lag = false;

// 创建
timer_id_t timer_id = recurring_timer_create(&config);
recurring_timer_set_callback(timer_id, on_periodic, NULL);

// 启动
recurring_timer_start(timer_id);

// 运行...
sleep(10);

// 停止
recurring_timer_stop(timer_id);
recurring_timer_destroy(timer_id);
```

### 6.2 弹性间隔
```c
// 配置
RecurringTimerConfig config;
config.type = RECURRING_FLEXIBLE;
config.interval_ms = 1000;     // 基础1秒
config.min_interval_ms = 500;  // 最小0.5秒
config.max_interval_ms = 2000; // 最大2秒

// 创建
timer_id_t timer_id = recurring_timer_create(&config);
recurring_timer_set_callback(timer_id, on_random_interval, NULL);
recurring_timer_start(timer_id);
```

### 6.3 限制触发次数
```c
// 配置：最多触发10次
RecurringTimerConfig config;
config.type = RECURRING_FIXED;
config.interval_ms = 1000;
config.max_fire_count = 10;  // 最多10次

timer_id_t timer_id = recurring_timer_create(&config);
recurring_timer_set_callback(timer_id, on_limited, NULL);
recurring_timer_start(timer_id);

// 等待完成
while (!recurring_timer_is_completed(timer_id)) {
    sleep_ms(100);
}

printf("Timer completed\n");
```

### 6.4 跳过触发
```c
timer_id_t timer_id = recurring_timer_create(&config);
recurring_timer_set_callback(timer_id, on_periodic, NULL);
recurring_timer_start(timer_id);

// 运行一段时间
sleep(5);

// 跳过下一次触发
recurring_timer_skip_next(timer_id);
printf("Skipping next fire\n");

// 继续运行
sleep(2);
```

### 6.5 获取统计
```c
RecurringTimerStats stats;
recurring_timer_get_stats(timer_id, &stats);

printf("Recurring Timer Statistics:\n");
printf("  Type: %d\n", stats.type);
printf("  Fire Count: %d\n", stats.fire_count);
printf("  Remaining Fires: %d\n", stats.remaining_fires);
printf("  Interval: %ld ms\n", stats.interval_ms);
printf("  Actual Interval: %ld ms\n", stats.actual_interval_ms);
printf("  Is Paused: %d\n", stats.is_paused);
printf("  Skip Next: %d\n", stats.skip_next);
```

## 7. 性能优化

### 7.1 减少锁竞争
- 短临界区
- 快速释放锁
- 原子操作

### 7.2 精确调度
- 基于当前时间
- 避免累积漂移
- 精确计算下次时间

### 7.3 内存优化
- 对象池复用
- 预分配内存

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 使用Mutex保护状态
- 原子操作更新计数

## 9. 测试策略

### 9.1 单元测试
- 各种循环类型
- 触发次数限制
- 跳过机制
- 暂停和恢复

### 9.2 功能测试
- 精确度测试
- 漂移测试
- 边界条件

## 10. 循环定时器扩展

### 10.1 高级功能
- 动态调整间隔
- 基于负载调整
- 自适应策略

### 10.2 监控
- 实时监控
- 性能分析

### 10.3 集成
- 与TimerManager集成
- 与任务调度器集成
