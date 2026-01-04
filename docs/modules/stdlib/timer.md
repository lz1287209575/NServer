# Timer 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Timer（基础定时器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Atomic（原子操作）
  - Mutex（互斥锁）
  - Thread（线程）
  - Condition（条件变量）
- **被依赖模块**: 
  - TimerHeap（定时器堆）
  - TimerWheel（时间轮定时器）
  - TimerManager（定时器管理器）
  - 所有需要定时功能的模块

### 1.2 设计目标
- 提供基础的单次和循环定时器
- 实现高精度定时
- 支持毫秒级精度
- 提供定时器回调机制
- 支持定时器取消和重置

### 1.3 核心功能
- 创建和销毁定时器
- 单次定时器
- 循环定时器
- 定时器回调
- 取消定时器
- 重置定时器
- 定时器状态查询

## 2. 数据结构设计

### 2.1 TimerType（定时器类型）
```c
typedef enum TimerType {
    TIMER_TYPE_ONESHOT,       // 单次定时器
    TIMER_TYPE_RECURRING      // 循环定时器
} TimerType;
```

### 2.2 TimerState（定时器状态）
```c
typedef enum TimerState {
    TIMER_STATE_STOPPED,      // 已停止
    TIMER_STATE_RUNNING,      // 运行中
    TIMER_STATE_PAUSED,       // 已暂停
    TIMER_STATE_EXPIRED       // 已过期
} TimerState;
```

### 2.3 TimerConfig（定时器配置）
```c
typedef struct TimerConfig {
    TimerType type;           // 定时器类型
    int64_t interval_ms;      // 间隔时间（毫秒）
    int64_t initial_delay_ms; // 初始延迟（毫秒）
    bool auto_reset;         // 自动重置（仅单次定时器）
} TimerConfig;
```

### 2.4 TimerCallback（定时器回调）
```c
typedef void (*timer_callback_t)(void* user_data);
```

### 2.5 Timer（定时器）
```c
typedef struct Timer {
    TimerType type;
    TimerState state;
    timer_id_t timer_id;
    int64_t interval_ms;
    int64_t initial_delay_ms;
    int64_t next_fire_time;  // 下一次触发时间
    int64_t start_time;       // 开始时间
    int64_t fire_count;       // 触发次数
    timer_callback_t callback;
    void* user_data;
    mutex_t mutex;
    bool is_active;
    bool auto_reset;
} Timer;
```

### 2.6 TimerStats（定时器统计）
```c
typedef struct TimerStats {
    TimerState state;
    int64_t interval_ms;
    int64_t total_fire_count;
    int64_t total_run_time_ms;
    double avg_fire_interval_ms;
    double min_fire_interval_ms;
    double max_fire_interval_ms;
    int64_t last_fire_time;
} TimerStats;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 创建定时器
timer_id_t timer_create(TimerConfig* config);

// 销毁定时器
int timer_destroy(timer_id_t timer_id);

// 初始化定时器（预分配）
int timer_init(Timer* timer, TimerConfig* config);

// 清理定时器
int timer_cleanup(Timer* timer);
```

### 3.2 启动和停止
```c
// 启动定时器
int timer_start(timer_id_t timer_id);

// 停止定时器
int timer_stop(timer_id_t timer_id);

// 暂停定时器
int timer_pause(timer_id_t timer_id);

// 恢复定时器
int timer_resume(timer_id_t timer_id);

// 重置定时器
int timer_reset(timer_id_t timer_id);
```

### 3.3 回调设置
```c
// 设置回调函数
int timer_set_callback(timer_id_t timer_id, timer_callback_t callback, void* user_data);

// 获取回调函数
timer_callback_t timer_get_callback(timer_id_t timer_id);

// 获取用户数据
void* timer_get_user_data(timer_id_t timer_id);
```

### 3.4 查询和统计
```c
// 获取定时器状态
TimerState timer_get_state(timer_id_t timer_id);

// 获取定时器类型
TimerType timer_get_type(timer_id_t timer_id);

// 获取触发次数
int64_t timer_get_fire_count(timer_id_t timer_id);

// 获取统计信息
int timer_get_stats(timer_id_t timer_id, TimerStats* stats);

// 获取下一次触发时间
int64_t timer_get_next_fire_time(timer_id_t timer_id);

// 检查定时器是否激活
bool timer_is_active(timer_id_t timer_id);
```

### 3.5 定时器控制
```c
// 设置间隔时间
int timer_set_interval(timer_id_t timer_id, int64_t interval_ms);

// 获取间隔时间
int64_t timer_get_interval(timer_id_t timer_id);

// 设置初始延迟
int timer_set_initial_delay(timer_id_t timer_id, int64_t delay_ms);

// 设置自动重置
int timer_set_auto_reset(timer_id_t timer_id, bool auto_reset);
```

### 3.6 高级功能
```c
// 修改定时器配置
int timer_reconfigure(timer_id_t timer_id, TimerConfig* config);

// 触发定时器（立即触发一次）
int timer_fire_now(timer_id_t timer_id);

// 取消定时器
int timer_cancel(timer_id_t timer_id);

// 检查定时器是否过期
bool timer_is_expired(timer_id_t timer_id);
```

## 4. 架构设计

### 4.1 定时器架构图
```
┌─────────────────────────────────────────────────────────┐
│                    Timer Module                         │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Object                          │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Type (Oneshot/Recurring)                │        │
│  │  • State (Stopped/Running/Paused)          │        │
│  │  • Timer ID                               │        │
│  │  • Interval                               │        │
│  │  • Initial Delay                          │        │
│  │  • Next Fire Time                         │        │
│  │  • Fire Count                             │        │
│  │  • Callback                               │        │
│  │  • User Data                              │        │
│  │  • Mutex                                  │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ operations                                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Operations                     │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Start / Stop                               │        │
│  │  Pause / Resume                            │        │
│  │  Reset                                      │        │
│  │  Cancel                                     │        │
│  │  Set Interval                              │        │
│  │  Set Callback                              │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Manager (Global)                │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Timer Registry (Hash Map)               │        │
│  │  • Timer ID Generator                      │        │
│  │  • Statistics                              │        │
│  │  • Cleanup Thread                          │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ manages                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Timer Worker Thread                   │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Sleep until next fire time              │        │
│  │  • Wake up and trigger callback             │        │
│  │  • Update next fire time                    │        │
│  │  • For oneshot: stop                       │        │
│  │  • For recurring: schedule next           │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ invokes                                     │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Callback                              │        │
│  │  user_callback(user_data)                  │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • Atomic (Atomic Operations)                          │
│  • Mutex (Synchronization)                             │
│  • Thread (Thread Support)                             │
│  • Condition (Condition Variables)                      │
│  • Platform (Time Functions)                           │
└─────────────────────────────────────────────────────────┘
```

### 4.2 启动流程图
```
timer_start()
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check State        │
│  (must be STOPPED)  │
└──────────────────────┘
         │
         │ stopped?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Set State: RUNNING │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Calculate Next     │
│  Fire Time          │
│  (initial_delay)    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Start Worker       │
│  Thread             │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Record Start Time  │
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

### 4.3 定时器触发流程图
```
Timer Worker Thread
         │
         ▼
┌──────────────────────┐
│  Wait Until Next    │
│  Fire Time          │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Acquire Mutex      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check State        │
│  (must be RUNNING)  │
└──────────────────────┘
         │
         │ running?
         ▼
      ┌──┴──┐
      │ Yes │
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
│  Check Type         │
└──────────────────────┘
         │
    ┌────┴────┬────────┐
    ▼         ▼        ▼
 Oneshot  Recurring  ...
    │         │        │
    ▼         ▼        │
┌─────┐  ┌─────────┐  │
│Stop │  │Schedule │  │
└─────┘  │Next Fire│  │
         └─────────┘  │
             │         │
             └────┬────┘
                  │
                  ▼
         ┌─────────────────┐
         │ Release Mutex   │
         └─────────────────┘
                  │
                  ▼
              Loop
```

## 5. 实现细节

### 5.1 时间获取
- 使用平台高精度时间函数
- Linux: clock_gettime(CLOCK_MONOTONIC)
- macOS: mach_absolute_time()
- Windows: QueryPerformanceCounter()

### 5.2 定时器ID管理
- 使用原子递增器生成唯一ID
- 使用HashMap存储定时器
- 支持快速查找

### 5.3 定时器状态管理
- 使用Mutex保护状态
- 原子操作更新状态
- 状态转换严格检查

### 5.4 定时器触发
- 独立工作线程
- 使用条件变量等待
- 精确计算等待时间

### 5.5 循环定时器
- 触发后计算下一次时间
- 考虑回调执行时间
- 避免时间漂移

### 5.6 单次定时器
- 触发后自动停止
- 支持auto_reset重新启动

### 5.7 内存管理
- Timer对象动态分配
- 使用ArenaAllocator管理
- 支持对象池复用

## 6. 使用示例

### 6.1 单次定时器
```c
// 定时器回调
void on_timeout(void* user_data) {
    printf("Timer fired!\n");
}

// 创建单次定时器
TimerConfig config;
config.type = TIMER_TYPE_ONESHOT;
config.interval_ms = 5000;  // 5秒
config.initial_delay_ms = 0;
config.auto_reset = false;

timer_id_t timer_id = timer_create(&config);
if (timer_id == INVALID_TIMER_ID) {
    // 创建失败
}

// 设置回调
timer_set_callback(timer_id, on_timeout, NULL);

// 启动定时器
timer_start(timer_id);

// 等待定时器触发
// ...

// 停止定时器（如果需要）
timer_stop(timer_id);

// 销毁定时器
timer_destroy(timer_id);
```

### 6.2 循环定时器
```c
// 定时器回调
void on_periodic(void* user_data) {
    static int count = 0;
    printf("Periodic timer fired: %d\n", ++count);
}

// 创建循环定时器
TimerConfig config;
config.type = TIMER_TYPE_RECURRING;
config.interval_ms = 1000;  // 1秒
config.initial_delay_ms = 0;
config.auto_reset = false;

timer_id_t timer_id = timer_create(&config);

// 设置回调
timer_set_callback(timer_id, on_periodic, NULL);

// 启动定时器
timer_start(timer_id);

// 运行一段时间
sleep(10);

// 停止定时器
timer_stop(timer_id);

// 销毁定时器
timer_destroy(timer_id);
```

### 6.3 带初始延迟的定时器
```c
// 创建带初始延迟的定时器
TimerConfig config;
config.type = TIMER_TYPE_ONESHOT;
config.interval_ms = 5000;  // 触发后等待5秒
config.initial_delay_ms = 3000;  // 初始延迟3秒
config.auto_reset = false;

timer_id_t timer_id = timer_create(&config);
timer_set_callback(timer_id, on_timeout, NULL);
timer_start(timer_id);

// 定时器将在3秒后首次触发
```

### 6.4 暂停和恢复
```c
// 启动定时器
timer_id_t timer_id = timer_create(&config);
timer_set_callback(timer_id, on_periodic, NULL);
timer_start(timer_id);

// 运行一段时间
sleep(5);

// 暂停定时器
timer_pause(timer_id);

// 暂停一段时间
sleep(3);

// 恢复定时器
timer_resume(timer_id);

// 定时器继续运行
// ...

timer_stop(timer_id);
timer_destroy(timer_id);
```

### 6.5 重置定时器
```c
// 启动定时器
timer_id_t timer_id = timer_create(&config);
timer_set_callback(timer_id, on_periodic, NULL);
timer_start(timer_id);

// 运行一段时间后重置
sleep(5);
timer_reset(timer_id);  // 重新开始计时

// 定时器重新计算下一次触发时间
// ...

timer_stop(timer_id);
timer_destroy(timer_id);
```

### 6.6 获取统计信息
```c
// 获取统计
TimerStats stats;
timer_get_stats(timer_id, &stats);

printf("Timer Statistics:\n");
printf("  State: %d\n", stats.state);
printf("  Interval: %ld ms\n", stats.interval_ms);
printf("  Total Fire Count: %ld\n", stats.total_fire_count);
printf("  Total Run Time: %ld ms\n", stats.total_run_time_ms);
printf("  Avg Fire Interval: %.2f ms\n", stats.avg_fire_interval_ms);
printf("  Min Fire Interval: %.2f ms\n", stats.min_fire_interval_ms);
printf("  Max Fire Interval: %.2f ms\n", stats.max_fire_interval_ms);
```

## 7. 性能优化

### 7.1 高精度定时
- 使用MONOTONIC时钟
- 避免系统时间调整影响
- 精确到微秒

### 7.2 减少锁竞争
- 短暂持有锁
- 快速释放锁
- 使用原子操作

### 7.3 批量处理
- 支持多个定时器
- 共享工作线程
- 批量唤醒

### 7.4 内存优化
- 对象池复用
- 预分配Timer对象
- 减少内存分配

### 7.5 CPU优化
- 低功耗模式
- 精确唤醒
- 避免忙等待

## 8. 线程安全

### 8.1 线程安全保证
- 所有操作都是线程安全的
- 使用Mutex保护状态
- 原子操作更新统计

### 8.2 锁策略
- 细粒度锁: 只在必要时加锁
- 短临界区: 快速释放锁
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `timer_start()` - 线程安全
- `timer_stop()` - 线程安全
- `timer_set_callback()` - 线程安全
- `timer_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 创建和销毁
- 启动和停止
- 单次定时器
- 循环定时器
- 暂停和恢复
- 重置定时器
- 统计信息

### 9.2 性能测试
- 定时精度测试
- 大量定时器
- 高频触发
- CPU使用率

### 9.3 并发测试
- 多线程并发操作
- 定时器竞争
- 状态转换

### 9.4 压力测试
- 大量定时器
- 长时间运行
- 边界条件

## 10. 定时器扩展

### 10.1 高级功能
- 可变间隔定时器
- 随机间隔定时器
- 基于条件的定时器

### 10.2 性能优化
- 硬件定时器
- 时间片调度
- 优先级队列

### 10.3 监控和调试
- 实时监控
- 性能分析
- 调试工具

### 10.4 集成
- 与事件循环集成
- 与协程集成
- 与任务调度器集成

### 10.5 未来特性
- 跨进程定时器
- 分布式定时器
- 容错机制
