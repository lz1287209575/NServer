# Logger 模块设计文档

## 1. 模块概述

**模块名称**：Logger  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/logger.h`, `src/stdlib/src/logger.c`  
**职责**：提供线程安全的日志系统，支持滚动文件和多级别输出

### 1.1 设计目标

- 线程安全：支持多线程并发写日志
- 高性能：异步写日志，最小化对业务影响
- 滚动文件：自动文件轮转，避免磁盘耗尽
- 多级别：DEBUG/INFO/WARN/ERROR/FATAL
- 格式化：自定义日志格式
- 灵活输出：文件、控制台、回调

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 异步日志 | 后台线程写日志 |
| 滚动文件 | 按大小/时间轮转 |
| 日志级别 | DEBUG/INFO/WARN/ERROR/FATAL |
| 格式化 | 自定义格式模板 |
| 多输出 | 文件+控制台+回调 |
| 性能监控 | 日志吞吐量、延迟统计 |

## 2. 数据结构设计

### 2.1 日志级别

```c
typedef enum LogLevel {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_ERROR = 3,
    LOG_LEVEL_FATAL = 4
} LogLevel_t;
```

### 2.2 日志条目

```c
typedef struct LogEntry {
    LogLevel_t level;           // 日志级别
    uint64_t timestamp;         // 时间戳（微秒）
    uint64_t thread_id;         // 线程ID
    const char* file;           // 文件名
    uint32_t line;             // 行号
    const char* function;       // 函数名
    char message[4096];        // 日志消息
} LogEntry_t;
```

### 2.3 日志配置

```c
typedef struct LogConfig {
    LogLevel_t min_level;      // 最低日志级别
    char log_file_path[512];   // 日志文件路径
    uint32_t max_file_size;    // 单文件最大大小（字节）
    uint32_t max_file_count;   // 最大文件数量
    bool enable_console;       // 是否输出到控制台
    bool enable_async;         // 是否异步写日志
    uint32_t queue_size;       // 异步队列大小
    const char* format;        // 日志格式模板
} LogConfig_t;
```

### 2.4 日志上下文

```c
typedef struct LogContext {
    char key[64];
    char value[256];
} LogContext_t;

typedef struct LoggerContext {
    LogContext_t contexts[16];
    uint32_t count;
} LoggerContext_t;
```

## 3. 核心接口设计

### 3.1 初始化接口

```c
// 初始化日志系统（使用默认配置）
int logger_init(void);

// 初始化日志系统（使用自定义配置）
int logger_init_with_config(const LogConfig_t* config);

// 清理日志系统
int logger_cleanup(void);
```

### 3.2 日志输出接口

```c
// 输出日志
void logger_log(LogLevel_t level, const char* file, uint32_t line,
               const char* function, const char* format, ...);

// 宏定义（自动获取文件、行号、函数）
#define LOG_DEBUG(fmt, ...) logger_log(LOG_LEVEL_DEBUG, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)  logger_log(LOG_LEVEL_INFO, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  logger_log(LOG_LEVEL_WARN, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) logger_log(LOG_LEVEL_ERROR, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_FATAL(fmt, ...) logger_log(LOG_LEVEL_FATAL, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
```

### 3.3 配置接口

```c
// 设置日志级别
int logger_set_level(LogLevel_t level);

// 获取当前日志级别
LogLevel_t logger_get_level(void);

// 添加日志输出
int logger_add_output(const char* path);

// 移除日志输出
int logger_remove_output(const char* path);

// 设置日志格式
int logger_set_format(const char* format);
```

### 3.4 上下文接口

```c
// 设置日志上下文
int logger_set_context(const char* key, const char* value);

// 清除日志上下文
int logger_clear_context(const char* key);

// 获取当前上下文
LoggerContext_t* logger_get_context(void);
```

### 3.5 性能监控接口

```c
// 获取日志统计信息
typedef struct LogStats {
    uint64_t total_entries;     // 总日志条数
    uint64_t dropped_entries;   // 丢弃的日志条数
    uint64_t write_errors;      // 写入错误数
    uint64_t avg_latency_us;    // 平均延迟（微秒）
    uint64_t max_latency_us;    // 最大延迟（微秒）
} LogStats_t;

LogStats_t logger_get_stats(void);

// 重置统计信息
void logger_reset_stats(void);
```

## 4. 架构设计

### 4.1 整体架构

```
┌─────────────────────────────────────────────────┐
│              Logger Module                    │
├─────────────────────────────────────────────────┤
│  API Layer                                   │
│  - logger_log()                              │
│  - LOG_DEBUG/INFO/WARN/ERROR/FATAL           │
├─────────────────────────────────────────────────┤
│  Formatter Layer                              │
│  - format_log_entry()                         │
│  - apply_format_template()                    │
├─────────────────────────────────────────────────┤
│  Async Layer                                  │
│  - log_queue (LockFreeQueue)                 │
│  - worker_thread                             │
├─────────────────────────────────────────────────┤
│  File Rotation Layer                          │
│  - check_rotation()                           │
│  - rotate_file()                             │
├─────────────────────────────────────────────────┤
│  Output Layer                                 │
│  - file_output                               │
│  - console_output                             │
│  - callback_output                           │
└─────────────────────────────────────────────────┘
```

### 4.2 异步日志流程

```
Application Thread          Async Log Thread
       │                           │
       │ logger_log()              │
       │ ──────────────────────>   │
       │   LogEntry               │
       │                           │
       │   push to queue          │
       │ ──────────────────────>   │
       │                           │
       │   return (async)        │
       │                           │
       │                           │ pop
       │                           │
       │                     format
       │                           │
       │                     write file
       │                           │
       │                     rotate if needed
```

### 4.3 文件滚动流程

```
Current File (100MB) ──> Check Rotation
                             │
                             ├── Size > max_size? ──> Yes ──> Rotate
                             │
                             └── No ──> Continue Writing

Rotation Process:
  current.log.3 ──> delete
  current.log.2 ──> rename to current.log.3
  current.log.1 ──> rename to current.log.2
  current.log     ──> rename to current.log.1
  current.log     ──> create new file
```

## 5. 实现细节

### 5.1 异步队列

```c
typedef struct LogQueue {
    LogEntry_t* entries;
    uint32_t capacity;
    uint32_t head;
    uint32_t tail;
    Atomic_t size;
} LogQueue_t;

// 环形缓冲区实现
int log_queue_push(LogQueue_t* queue, const LogEntry_t* entry);
int log_queue_pop(LogQueue_t* queue, LogEntry_t* entry);
```

### 5.2 格式化器

```c
// 支持的格式占位符
// %Y: 年
// %M: 月
// %D: 日
// %H: 时
// %m: 分
// %s: 秒
// %T: 时间戳
// %L: 日志级别
// %t: 线程ID
// %F: 文件名
// %l: 行号
// %f: 函数名
// %m: 消息

const char* DEFAULT_FORMAT = "[%Y-%M-%D %H:%m:%s.%T] [%L] [%t] [%F:%l:%f] %m";

void format_log_entry(char* buffer, size_t size, const LogEntry_t* entry,
                    const char* format);
```

### 5.3 文件滚动

```c
int check_file_rotation(FILE* fp, const LogConfig_t* config) {
    long current_size = ftell(fp);
    if (current_size >= config->max_file_size) {
        return rotate_file(config);
    }
    return 0;
}

int rotate_file(const LogConfig_t* config) {
    for (int i = config->max_file_count - 1; i > 0; --i) {
        char old_name[512], new_name[512];
        snprintf(old_name, sizeof(old_name), "%s.%d", config->log_file_path, i - 1);
        snprintf(new_name, sizeof(new_name), "%s.%d", config->log_file_path, i);
        rename(old_name, new_name);
    }
    return rename(config->log_file_path,
                 format("%s.0", config->log_file_path));
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "logger.h"

int main(void) {
    // 使用默认配置初始化
    logger_init();
    
    // 输出不同级别的日志
    LOG_DEBUG("Debug message: value = %d", 42);
    LOG_INFO("Application started");
    LOG_WARN("Warning: config file not found, using defaults");
    LOG_ERROR("Failed to connect to server: %s", "Connection timeout");
    
    logger_cleanup();
    return 0;
}
```

### 6.2 自定义配置

```c
int main(void) {
    LogConfig_t config;
    memset(&config, 0, sizeof(config));
    
    config.min_level = LOG_LEVEL_DEBUG;
    strcpy(config.log_file_path, "logs/app.log");
    config.max_file_size = 100 * 1024 * 1024;  // 100MB
    config.max_file_count = 10;
    config.enable_console = true;
    config.enable_async = true;
    config.queue_size = 10000;
    config.format = "[%Y-%M-%D %H:%m:%s] [%L] %m";
    
    logger_init_with_config(&config);
    
    LOG_INFO("Application started with custom config");
    
    logger_cleanup();
    return 0;
}
```

### 6.3 使用上下文

```c
void handle_request(int user_id, const char* request) {
    // 设置上下文
    logger_set_context("user_id", format("%d", user_id));
    logger_set_context("request_id", generate_request_id());
    
    LOG_INFO("Processing request");
    
    // 业务逻辑
    process_request(request);
    
    // 清除上下文
    logger_clear_context("user_id");
    logger_clear_context("request_id");
}
```

### 6.4 性能监控

```c
void monitor_logger_performance(void) {
    while (1) {
        sleep(60);  // 每分钟
        
        LogStats_t stats = logger_get_stats();
        LOG_INFO("Logger Stats:");
        LOG_INFO("  Total: %lu", stats.total_entries);
        LOG_INFO("  Dropped: %lu", stats.dropped_entries);
        LOG_INFO("  Errors: %lu", stats.write_errors);
        LOG_INFO("  Avg Latency: %lu us", stats.avg_latency_us);
        LOG_INFO("  Max Latency: %lu us", stats.max_latency_us);
        
        // 重置统计
        logger_reset_stats();
    }
}
```

## 7. 性能优化

### 7.1 异步日志

- 使用无锁队列（LockFreeQueue）
- 单线程写日志（避免锁竞争）
- 批量写入（减少系统调用）

### 7.2 内存优化

- 使用环形缓冲区
- 预分配内存（避免运行时分配）
- 对象池管理LogEntry

### 7.3 格式化优化

- 缓存格式化结果
- 避免重复格式化时间戳
- 使用快速字符串操作

### 7.4 文件I/O优化

- 使用缓冲写入
- 批量写入（积累一定量后写入）
- 使用mmap（可选）

## 8. 线程安全

### 8.1 并发模型

```
┌─────────────┐  ┌─────────────┐  ┌─────────────┐
│  Thread 1   │  │  Thread 2   │  │  Thread N   │
│  LOG_INFO   │  │  LOG_DEBUG  │  │  LOG_ERROR  │
└──────┬──────┘  └──────┬──────┘  └──────┬──────┘
       │                  │                  │
       └──────────────────┼──────────────────┘
                          │
                    push to queue
                    (LockFreeQueue)
                          │
                          ↓
                   ┌───────────────┐
                   │ Log Writer     │
                   │ Thread (Single)│
                   └───────┬───────┘
                           │
                     format & write
                           │
                           ↓
                      ┌────────┐
                      │  Disk  │
                      └────────┘
```

### 8.2 锁策略

- 生产者：无锁（使用CAS操作）
- 消费者：单线程（无需锁）
- 队列：环形缓冲区 + 原子操作

## 9. 测试策略

### 9.1 单元测试

```c
void test_logger_basic(void) {
    logger_init();
    
    LOG_INFO("Test message");
    
    logger_cleanup();
    
    // 验证文件存在
    assert(file_exists("logs/app.log"));
}

void test_logger_levels(void) {
    logger_set_level(LOG_LEVEL_WARN);
    
    LOG_DEBUG("Should not appear");
    LOG_INFO("Should not appear");
    LOG_WARN("Should appear");
    LOG_ERROR("Should appear");
    
    // 验证只有WARN和ERROR级别被记录
    assert(log_file_contains("Should appear"));
    assert(!log_file_contains("Should not appear"));
}
```

### 9.2 性能测试

```c
void test_logger_throughput(void) {
    logger_init();
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 1000000; ++i) {
        LOG_INFO("Performance test message %d", i);
    }
    
    uint64_t end = platform_get_current_time_us();
    uint64_t elapsed_us = end - start;
    
    double throughput = 1000000.0 / (elapsed_us / 1000000.0);
    printf("Logger throughput: %.0f messages/sec\n", throughput);
    
    logger_cleanup();
}
```

### 9.3 压力测试

```c
void test_logger_concurrent(void) {
    logger_init();
    
    const int THREAD_COUNT = 10;
    Thread_t* threads[THREAD_COUNT];
    
    // 创建多个线程并发写日志
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads[i] = thread_create(worker_thread, NULL);
    }
    
    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(threads[i]);
    }
    
    // 验证所有日志都被写入
    LogStats_t stats = logger_get_stats();
    assert(stats.total_entries == THREAD_COUNT * 100000);
    
    logger_cleanup();
}
```

## 10. 未来扩展

### 10.1 计划功能

- 远程日志（发送到日志服务器）
- 日志压缩（压缩旧日志文件）
- 日志搜索（快速检索历史日志）
- 日志采样（高频日志降采样）

### 10.2 性能优化

- SIMD优化（格式化）
- 零拷贝（直接写入网络）
- 延迟刷新（批量刷新策略）
