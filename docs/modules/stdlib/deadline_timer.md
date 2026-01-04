# DeadlineTimer 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: DeadlineTimer（截止时间定时器）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Timer（基础定时器）
  - Atomic（原子操作）
- **被依赖模块**: 
  - 需要超时控制的模块
  - 需要截止时间的模块

### 1.2 设计目标
- 提供截止时间定时器
- 支持绝对时间和相对时间
- 支持截止时间回调
- 支持截止时间延期
- 提供时间剩余查询

### 1.3 核心功能
- 创建截止时间定时器
- 设置截止时间
- 延期截止时间
- 查询剩余时间
- 取消定时器

## 2. 数据结构设计

```c
typedef struct DeadlineTimer {
    Timer base_timer;
    int64_t deadline_ms;
    bool is_absolute;
    timer_callback_t on_deadline;
    timer_callback_t on_expired;
    mutex_t mutex;
} DeadlineTimer;

typedef struct DeadlineTimerStats {
    int64_t deadline_ms;
    int64_t remaining_ms;
    bool is_absolute;
    bool is_expired;
    bool is_active;
} DeadlineTimerStats;
```

## 3. 核心接口设计

```c
timer_id_t deadline_timer_create(int64_t deadline_ms, bool is_absolute);
int deadline_timer_set_callback(timer_id_t timer_id, timer_callback_t on_deadline, timer_callback_t on_expired);
int deadline_timer_extend(timer_id_t timer_id, int64_t extra_ms);
int64_t deadline_timer_get_remaining(timer_id_t timer_id);
bool deadline_timer_is_expired(timer_id_t timer_id);
int deadline_timer_get_stats(timer_id_t timer_id, DeadlineTimerStats* stats);
```

## 4. 使用示例

```c
// 5秒后过期
timer_id_t timer = deadline_timer_create(5000, false);
deadline_timer_set_callback(timer, on_timeout, on_expired);

// 延期3秒
deadline_timer_extend(timer, 3000);

// 查询剩余时间
int64_t remaining = deadline_timer_get_remaining(timer);
```

## 5. 实现细节、架构设计、性能优化、线程安全、测试策略、扩展
（参考Timer模块，简化版）
