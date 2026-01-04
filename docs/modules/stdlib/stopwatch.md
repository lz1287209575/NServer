# Stopwatch 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Stopwatch（秒表）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - Platform（平台时间函数）
- **被依赖模块**: 
  - 需要计时的模块
  - 性能测试模块

### 1.2 设计目标
- 提供高精度计时功能
- 支持启动、暂停、停止
- 支持分段计时
- 提供多种时间单位
- 高精度计时

### 1.3 核心功能
- 启动和停止秒表
- 暂停和恢复
- 获取经过时间
- 分段计时
- 重置秒表

## 2. 数据结构设计

```c
typedef struct Stopwatch {
    int64_t start_time_ns;
    int64_t elapsed_ns;
    bool is_running;
    bool is_paused;
    char name[64];
    int64_t split_count;
} Stopwatch;

typedef struct StopwatchLap {
    int64_t lap_time_ns;
    int64_t total_time_ns;
    int64_t timestamp_ns;
} StopwatchLap;
```

## 3. 核心接口设计

```c
int stopwatch_init(Stopwatch* sw, const char* name);
int stopwatch_start(Stopwatch* sw);
int stopwatch_stop(Stopwatch* sw);
int stopwatch_pause(Stopwatch* sw);
int stopwatch_resume(Stopwatch* sw);
int stopwatch_reset(Stopwatch* sw);
int64_t stopwatch_elapsed_ns(Stopwatch* sw);
double stopwatch_elapsed_ms(Stopwatch* sw);
double stopwatch_elapsed_s(Stopwatch* sw);
int stopwatch_lap(Stopwatch* sw, StopwatchLap* lap);
int stopwatch_get_laps(Stopwatch* sw, StopwatchLap* laps, int max_count);
bool stopwatch_is_running(Stopwatch* sw);
bool stopwatch_is_paused(Stopwatch* sw);
```

## 4. 使用示例

```c
Stopwatch sw;
stopwatch_init(&sw, "operation");

// 启动
stopwatch_start(&sw);

// 执行操作
do_something();

// 分段
StopwatchLap lap;
stopwatch_lap(&sw, &lap);
printf("Lap 1: %.3f ms\n", lap.lap_time_ns / 1000000.0);

// 继续操作
do_more();

// 停止
stopwatch_stop(&sw);

// 获取经过时间
printf("Elapsed: %.3f ms\n", stopwatch_elapsed_ms(&sw));
```

## 5. 实现细节
使用平台高精度时间函数：
- Linux: clock_gettime(CLOCK_MONOTONIC)
- macOS: mach_absolute_time()
- Windows: QueryPerformanceCounter()
