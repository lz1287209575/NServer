# Platform 模块设计文档

## 1. 模块概述

**模块名称**：Platform  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/platform.h`, `src/stdlib/src/platform.c`  
**职责**：提供跨平台抽象，屏蔽操作系统差异

### 1.1 设计目标

- 跨平台兼容：支持 Windows、Linux、macOS
- 零依赖：仅依赖C20标准库
- 高性能：最小化抽象开销
- 一致接口：统一的API设计

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 时间管理 | 高精度时间获取、时间格式化 |
| 内存管理 | 页大小、内存信息获取 |
| 线程管理 | 线程ID、CPU亲和性 |
| 系统信息 | CPU核心数、系统版本 |

## 2. 数据结构设计

### 2.1 系统信息

```c
typedef struct SystemInfo {
    uint32_t cpu_count;           // CPU核心数
    uint64_t total_memory;       // 总内存（字节）
    uint64_t available_memory;   // 可用内存（字节）
    uint32_t page_size;          // 页面大小
    char hostname[256];          // 主机名
    char os_version[64];         // 操作系统版本
} SystemInfo_t;
```

### 2.2 时间表示

```c
typedef struct Timestamp {
    uint64_t seconds;      // 秒
    uint64_t nanoseconds;  // 纳秒
} Timestamp_t;

typedef struct Duration {
    int64_t seconds;      // 秒（可为负）
    int64_t nanoseconds;  // 纳秒（可为负）
} Duration_t;
```

### 2.3 内存信息

```c
typedef struct MemoryInfo {
    uint64_t total_physical;    // 物理内存总量
    uint64_t available_physical; // 可用物理内存
    uint64_t total_virtual;     // 虚拟内存总量
    uint64_t available_virtual; // 可用虚拟内存
    uint64_t used_physical;     // 已用物理内存
} MemoryInfo_t;
```

## 3. 核心接口设计

### 3.1 时间管理接口

```c
// 获取当前时间（UTC）
Timestamp_t platform_get_current_time(void);

// 获取高精度时间戳（微秒）
uint64_t platform_get_current_time_us(void);

// 获取高精度时间戳（纳秒）
uint64_t platform_get_current_time_ns(void);

// 格式化时间戳
int platform_format_time(char* buffer, size_t size, Timestamp_t ts, const char* format);

// 解析时间戳
int platform_parse_time(Timestamp_t* ts, const char* str, const char* format);

// 计算时间差
Duration_t platform_time_diff(Timestamp_t start, Timestamp_t end);

// 时间戳 + 时长
Timestamp_t platform_time_add(Timestamp_t ts, Duration_t dur);
```

### 3.2 内存管理接口

```c
// 获取内存信息
MemoryInfo_t platform_get_memory_info(void);

// 获取页面大小
uint32_t platform_get_page_size(void);

// 内存对齐
void* platform_align_memory(void* ptr, size_t alignment);
```

### 3.3 系统信息接口

```c
// 获取系统信息
SystemInfo_t platform_get_system_info(void);

// 获取CPU核心数
uint32_t platform_get_cpu_count(void);

// 获取当前线程ID
uint64_t platform_get_thread_id(void);

// 获取当前进程ID
uint64_t platform_get_process_id(void);
```

### 3.4 工具接口

```c
// 睡眠（毫秒）
void platform_sleep(uint32_t milliseconds);

// 休眠（微秒）
void platform_sleep_us(uint32_t microseconds);

// CPU指令栅栏
void platform_cpu_fence(void);

// 空操作（编译器优化屏障）
void platform_nop(void);
```

## 4. 平台适配层设计

### 4.1 平台检测

```c
#ifdef _WIN32
    #define PLATFORM_WINDOWS 1
    #define PLATFORM_NAME "Windows"
#elif defined(__linux__)
    #define PLATFORM_LINUX 1
    #define PLATFORM_NAME "Linux"
#elif defined(__APPLE__)
    #define PLATFORM_APPLE 1
    #define PLATFORM_NAME "macOS"
#else
    #error "Unsupported platform"
#endif
```

### 4.2 Windows实现

```c
#ifdef PLATFORM_WINDOWS
    #include <windows.h>

    static uint64_t get_current_time_ns(void) {
        LARGE_INTEGER frequency, counter;
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&counter);
        return (counter.QuadPart * 1000000000ULL) / frequency.QuadPart;
    }

    void platform_sleep_us(uint32_t microseconds) {
        HANDLE timer = CreateWaitableTimer(NULL, TRUE, NULL);
        LARGE_INTEGER li;
        li.QuadPart = -((int64_t)microseconds * 10);
        SetWaitableTimer(timer, &li, 0, NULL, NULL, FALSE);
        WaitForSingleObject(timer, INFINITE);
        CloseHandle(timer);
    }
#endif
```

### 4.3 Linux实现

```c
#ifdef PLATFORM_LINUX
    #include <time.h>
    #include <unistd.h>

    static uint64_t get_current_time_ns(void) {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return ts.tv_sec * 1000000000ULL + ts.tv_nsec;
    }

    void platform_sleep_us(uint32_t microseconds) {
        usleep(microseconds);
    }
#endif
```

### 4.4 macOS实现

```c
#ifdef PLATFORM_APPLE
    #include <mach/mach_time.h>

    static uint64_t get_current_time_ns(void) {
        static mach_timebase_info_data_t timebase = {0};
        if (timebase.denom == 0) {
            mach_timebase_info(&timebase);
        }
        uint64_t time = mach_absolute_time();
        return (time * timebase.numer) / timebase.denom;
    }

    void platform_sleep_us(uint32_t microseconds) {
        usleep(microseconds);
    }
#endif
```

## 5. 使用示例

### 5.1 时间测量

```c
#include "platform.h"

void measure_function_performance(void) {
    Timestamp_t start = platform_get_current_time();
    
    // 执行函数
    do_work();
    
    Timestamp_t end = platform_get_current_time();
    Duration_t diff = platform_time_diff(start, end);
    
    uint64_t elapsed_us = (diff.seconds * 1000000ULL) + (diff.nanoseconds / 1000ULL);
    log_info("Function took %lu microseconds", elapsed_us);
}
```

### 5.2 内存监控

```c
void monitor_memory_usage(void) {
    MemoryInfo_t mem = platform_get_memory_info();
    
    log_info("Total Physical: %lu MB", mem.total_physical / (1024 * 1024));
    log_info("Available Physical: %lu MB", mem.available_physical / (1024 * 1024));
    log_info("Used Physical: %lu MB", mem.used_physical / (1024 * 1024));
    
    double usage_percent = (double)mem.used_physical / mem.total_physical * 100.0;
    log_info("Memory Usage: %.2f%%", usage_percent);
}
```

### 5.3 系统信息

```c
void print_system_info(void) {
    SystemInfo_t info = platform_get_system_info();
    
    log_info("Platform: %s", PLATFORM_NAME);
    log_info("OS Version: %s", info.os_version);
    log_info("CPU Cores: %u", info.cpu_count);
    log_info("Total Memory: %lu MB", info.total_memory / (1024 * 1024));
    log_info("Page Size: %u KB", info.page_size / 1024);
}
```

## 6. 架构图

### 6.1 Platform模块架构

```
┌─────────────────────────────────────────────────┐
│              Platform Module                    │
├─────────────────────────────────────────────────┤
│  Time Management                               │
│  - get_current_time()                         │
│  - format_time()                              │
│  - sleep(), sleep_us()                        │
├─────────────────────────────────────────────────┤
│  Memory Management                             │
│  - get_memory_info()                          │
│  - get_page_size()                            │
│  - align_memory()                             │
├─────────────────────────────────────────────────┤
│  System Info                                  │
│  - get_system_info()                          │
│  - get_cpu_count()                            │
│  - get_thread_id()                            │
├─────────────────────────────────────────────────┤
│  Utilities                                    │
│  - cpu_fence(), nop()                          │
└─────────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────────┐
│         Platform Abstraction Layer               │
├─────────────────────────────────────────────────┤
│  Windows API │ Linux API │ macOS API           │
└─────────────────────────────────────────────────┘
```

### 6.2 Platform模块依赖关系

```
Platform Module
    ↑
    │ 被依赖
    ↓
┌─────────────┬─────────────┬─────────────┐
│  Logger     │  ThreadPool │  Timer      │
│  Mutex      │  Thread     │  AsyncNetwork│
│  Semaphore  │  Coroutine  │  ...        │
└─────────────┴─────────────┴─────────────┘
```

## 7. 性能考虑

### 7.1 高精度时间

- Windows: `QueryPerformanceCounter` (亚微秒精度)
- Linux: `clock_gettime(CLOCK_MONOTONIC)` (纳秒精度)
- macOS: `mach_absolute_time` (纳秒精度)

### 7.2 内存对齐

- 使用平台默认对齐
- 避免内存碎片
- 优化缓存命中率

### 7.3 系统调用优化

- 缓存系统信息（避免重复查询）
- 延迟初始化（减少启动时间）
- 避免频繁的系统调用

## 8. 错误处理

### 8.1 错误码

```c
typedef enum PlatformError {
    PLATFORM_ERROR_SUCCESS = 0,
    PLATFORM_ERROR_INVALID_PARAM = -1,
    PLATFORM_ERROR_NOT_SUPPORTED = -2,
    PLATFORM_ERROR_OUT_OF_MEMORY = -3,
    PLATFORM_ERROR_SYSTEM = -4
} PlatformError_t;
```

### 8.2 错误处理策略

- 所有返回Timestamp的函数在失败时返回0
- 使用`platform_get_last_error()`获取详细错误信息
- 关键操作失败时记录日志

## 9. 测试策略

### 9.1 单元测试

```c
void test_platform_time_accuracy(void) {
    Timestamp_t start = platform_get_current_time();
    platform_sleep_us(100000);  // 100ms
    Timestamp_t end = platform_get_current_time();
    
    Duration_t diff = platform_time_diff(start, end);
    uint64_t elapsed_ms = (diff.seconds * 1000ULL) + (diff.nanoseconds / 1000000ULL);
    
    assert(elapsed_ms >= 90 && elapsed_ms <= 110);
}
```

### 9.2 跨平台测试

- Windows测试（MSVC）
- Linux测试（GCC/Clang）
- macOS测试（Clang）

## 10. 未来扩展

### 10.1 计划功能

- 文件系统抽象（file system）
- 网络配置获取（network config）
- 硬件信息（CPU型号、GPU信息）

### 10.2 性能优化

- 使用RDTSC指令（x86架构）
- SIMD优化（内存操作）
- 缓存系统信息
