# EventLoop 模块设计文档

## 1. 模块概述

**模块名称**：EventLoop  
**所属层级**：Engine Layer  
**文件路径**：`src/engine/include/event_loop.h`, `src/engine/src/event_loop.c`  
**职责**：提供跨平台的事件循环，支持epoll/kqueue/IOCP

### 1.1 设计目标

- 跨平台：Linux(epoll)、macOS(kqueue)、Windows(IOCP)
- 高性能：O(1)事件处理
- 异步I/O：ASIO风格的异步操作
- 可扩展：支持自定义事件类型
- 零阻塞：非阻塞事件处理

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 事件监听 | 监听文件描述符事件（读/写/错误） |
| 定时器管理 | 高精度定时器 |
| 异步I/O | 异步读/写操作 |
| 回调机制 | 事件回调注册 |
| 跨平台 | epoll/kqueue/IOCP抽象 |

## 2. 数据结构设计

### 2.1 事件类型

```c
typedef enum EventType {
    EVENT_TYPE_READ = 1 << 0,    // 可读事件
    EVENT_TYPE_WRITE = 1 << 1,   // 可写事件
    EVENT_TYPE_ERROR = 1 << 2,   // 错误事件
    EVENT_TYPE_HANGUP = 1 << 3,  // 挂起事件
    EVENT_TYPE_ALL = 0xFF         // 所有事件
} EventType_t;
```

### 2.2 事件上下文

```c
typedef struct EventContext {
    int fd;                    // 文件描述符
    EventType_t events;        // 监听的事件类型
    EventType_t revents;       // 实际发生的事件类型
    void* user_data;           // 用户数据
} EventContext_t;
```

### 2.3 事件回调

```c
typedef void (*EventCallback)(EventContext_t* ctx, EventType_t events);
typedef void (*TimerCallback)(void* user_data);
typedef void (*AsyncCallback)(int result, void* user_data);
```

### 2.4 事件循环

```c
typedef struct EventLoop {
    // 平台特定数据
    void* platform_data;
    
    // 事件上下文表
    HashMap_t* context_map;
    
    // 定时器管理
    TimerManager_t* timer_manager;
    
    // 运行状态
    volatile bool running;
    
    // 线程安全
    Mutex_t mutex;
    
    // 统计信息
    uint64_t loop_count;
    uint64_t event_count;
    uint64_t timeout_count;
} EventLoop_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建事件循环
EventLoop_t* event_loop_create(void);

// 销毁事件循环
void event_loop_destroy(EventLoop_t* loop);
```

### 3.2 事件监听

```c
// 添加事件监听
int event_loop_add(EventLoop_t* loop, int fd, EventType_t events,
                   EventCallback callback, void* user_data);

// 修改事件监听
int event_loop_modify(EventLoop_t* loop, int fd, EventType_t events);

// 移除事件监听
int event_loop_remove(EventLoop_t* loop, int fd);
```

### 3.3 异步I/O

```c
// 异步读
int event_loop_read(EventLoop_t* loop, int fd, void* buffer, size_t size,
                   AsyncCallback callback, void* user_data);

// 异步写
int event_loop_write(EventLoop_t* loop, int fd, const void* buffer, size_t size,
                    AsyncCallback callback, void* user_data);

// 异步接收（accept）
int event_loop_accept(EventLoop_t* loop, int listen_fd,
                     AsyncCallback callback, void* user_data);

// 异步连接（connect）
int event_loop_connect(EventLoop_t* loop, int fd,
                      const struct sockaddr* addr, socklen_t addrlen,
                      AsyncCallback callback, void* user_data);
```

### 3.4 定时器

```c
// 添加定时器
uint64_t event_loop_add_timer(EventLoop_t* loop, uint64_t delay_ms,
                               TimerCallback callback, void* user_data);

// 移除定时器
int event_loop_remove_timer(EventLoop_t* loop, uint64_t timer_id);

// 修改定时器
int event_loop_modify_timer(EventLoop_t* loop, uint64_t timer_id,
                          uint64_t delay_ms);
```

### 3.5 运行控制

```c
// 运行事件循环（阻塞）
int event_loop_run(EventLoop_t* loop);

// 运行一次（非阻塞）
int event_loop_run_once(EventLoop_t* loop, int timeout_ms);

// 停止事件循环
void event_loop_stop(EventLoop_t* loop);

// 检查是否运行中
bool event_loop_is_running(const EventLoop_t* loop);
```

## 4. 平台适配层设计

### 4.1 平台检测

```c
typedef enum EventLoopBackend {
    EVENT_LOOP_EPOLL,   // Linux
    EVENT_LOOP_KQUEUE,  // macOS/BSD
    EVENT_LOOP_IOCP,    // Windows
    EVENT_LOOP_SELECT   // Fallback
} EventLoopBackend_t;

EventLoopBackend_t event_loop_get_backend(void);
```

### 4.2 Linux (epoll)

```c
#ifdef __linux__
    #include <sys/epoll.h>

    typedef struct EpollData {
        int epoll_fd;
        struct epoll_event* events;
        int event_count;
    } EpollData_t;

    static int epoll_init(EventLoop_t* loop) {
        EpollData_t* data = malloc(sizeof(EpollData_t));
        data->epoll_fd = epoll_create1(EPOLL_CLOEXEC);
        data->event_count = 1024;
        data->events = malloc(sizeof(struct epoll_event) * data->event_count);
        loop->platform_data = data;
        return 0;
    }

    static int epoll_wait_events(EventLoop_t* loop, int timeout) {
        EpollData_t* data = loop->platform_data;
        return epoll_wait(data->epoll_fd, data->events,
                         data->event_count, timeout);
    }
#endif
```

### 4.3 macOS (kqueue)

```c
#ifdef __APPLE__
    #include <sys/event.h>

    typedef struct KqueueData {
        int kqueue_fd;
        struct kevent* events;
        int event_count;
    } KqueueData_t;

    static int kqueue_init(EventLoop_t* loop) {
        KqueueData_t* data = malloc(sizeof(KqueueData_t));
        data->kqueue_fd = kqueue();
        data->event_count = 1024;
        data->events = malloc(sizeof(struct kevent) * data->event_count);
        loop->platform_data = data;
        return 0;
    }

    static int kqueue_wait_events(EventLoop_t* loop, int timeout) {
        KqueueData_t* data = loop->platform_data;
        struct timespec ts;
        ts.tv_sec = timeout / 1000;
        ts.tv_nsec = (timeout % 1000) * 1000000;
        return kevent(data->kqueue_fd, NULL, 0,
                    data->events, data->event_count, &ts);
    }
#endif
```

### 4.4 Windows (IOCP)

```c
#ifdef _WIN32
    #include <windows.h>

    typedef struct IOCPData {
        HANDLE iocp_handle;
        OVERLAPPED* overlapped;
        int socket_count;
    } IOCPData_t;

    static int iocp_init(EventLoop_t* loop) {
        IOCPData_t* data = malloc(sizeof(IOCPData_t));
        data->iocp_handle = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
        loop->platform_data = data;
        return 0;
    }

    static int iocp_wait_events(EventLoop_t* loop, int timeout) {
        IOCPData_t* data = loop->platform_data;
        DWORD bytes_transferred;
        ULONG_PTR completion_key;
        OVERLAPPED* overlapped;
        return GetQueuedCompletionStatus(data->iocp_handle, &bytes_transferred,
                                       &completion_key, &overlapped, timeout);
    }
#endif
```

## 5. 架构图

### 5.1 EventLoop模块架构

```
┌─────────────────────────────────────────────────┐
│              EventLoop Module                 │
├─────────────────────────────────────────────────┤
│  API Layer                                    │
│  - event_loop_add()                          │
│  - event_loop_read/write/accept/connect()     │
│  - event_loop_add_timer()                     │
├─────────────────────────────────────────────────┤
│  Event Management                             │
│  - context_map (HashMap)                      │
│  - timer_manager                             │
├─────────────────────────────────────────────────┤
│  Platform Abstraction                         │
│  - epoll (Linux)                             │
│  - kqueue (macOS/BSD)                        │
│  - IOCP (Windows)                             │
└─────────────────────────────────────────────────┘
                    ↓
         ┌──────────┴──────────┐
         │   OS Kernel          │
         │ (epoll/kqueue/IOCP)  │
         └───────────────────────┘
```

### 5.2 事件循环流程

```
┌─────────┐
│  Start  │
└────┬────┘
     │
     ↓
┌─────────────────┐
│  event_loop_run()│
└────┬────────────┘
     │
     ↓
┌─────────────────┐      ┌─────────────────┐
│  Wait for Events│ <──> │  Timer Check    │
└────┬────────────┘      └────┬────────────┘
     │                         │
     ↓                         │
┌─────────────────┐             │
│  Process Events │             │
│  - READ         │             │
│  - WRITE        │             │
│  - ERROR        │             │
└────┬────────────┘             │
     │                         │
     └──────────┬──────────────┘
                │
                ↓
         ┌──────────────┐
         │  Callbacks    │
         └──────┬───────┘
                │
                ↓
         ┌──────────────┐
         │  Check Stop? │
         └──────┬───────┘
                │
         ┌──────┴──────┐
         │ Yes      No  │
         ↓             ↓
    ┌─────┐    ┌─────────┐
    │ Stop │    │ Continue │
    └─────┘    └─────────┘
```

### 5.3 异步I/O流程

```
Application Thread          EventLoop Thread
       │                         │
       │ event_loop_read()        │
       │ ──────────────────────> │
       │                         │
       │   submit async read      │
       │                         │
       │   return (async)         │
       │ <─────────────────────── │
       │                         │
       │   do other work          │
       │                         │
       │                         │ fd readable
       │                         │
       │                         │ complete async read
       │                         │
       │                         │ callback(result)
       │ <─────────────────────── │
       │                         │
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "event_loop.h"

void on_read(EventContext_t* ctx, EventType_t events) {
    if (events & EVENT_TYPE_READ) {
        char buffer[1024];
        int n = read(ctx->fd, buffer, sizeof(buffer));
        if (n > 0) {
            LOG_INFO("Received %d bytes", n);
        }
    }
}

void on_accept(EventContext_t* ctx, EventType_t events) {
    if (events & EVENT_TYPE_READ) {
        int client_fd = accept(ctx->fd, NULL, NULL);
        if (client_fd > 0) {
            event_loop_add(ctx->user_data, client_fd, EVENT_TYPE_READ,
                         on_read, ctx->user_data);
            LOG_INFO("New connection: fd=%d", client_fd);
        }
    }
}

int main(void) {
    EventLoop_t* loop = event_loop_create();
    
    // 创建监听socket
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    bind(listen_fd, ...);
    listen(listen_fd, 128);
    
    // 监听accept事件
    event_loop_add(loop, listen_fd, EVENT_TYPE_READ,
                 on_accept, loop);
    
    // 运行事件循环
    event_loop_run(loop);
    
    event_loop_destroy(loop);
    return 0;
}
```

### 6.2 异步I/O

```c
void on_read_complete(int result, void* user_data) {
    if (result > 0) {
        LOG_INFO("Read %d bytes asynchronously", result);
    } else {
        LOG_ERROR("Read failed: %d", result);
    }
}

void async_read_example(EventLoop_t* loop, int fd) {
    char buffer[1024];
    event_loop_read(loop, fd, buffer, sizeof(buffer),
                   on_read_complete, NULL);
    
    // 继续做其他工作
    do_other_work();
    
    // 当读完成时，on_read_complete会被调用
}
```

### 6.3 定时器

```c
void on_timer(void* user_data) {
    LOG_INFO("Timer triggered!");
}

void timer_example(EventLoop_t* loop) {
    // 添加1秒定时器
    uint64_t timer_id = event_loop_add_timer(loop, 1000, on_timer, NULL);
    
    // 运行事件循环
    event_loop_run(loop);
}
```

## 7. 性能优化

### 7.1 事件处理优化

- 批量处理：一次处理多个事件（epoll_wait的maxevents）
- 避免锁：单线程事件循环，无锁竞争
- 内存池：预分配事件上下文

### 7.2 定时器优化

- 时间轮算法：O(1)插入/删除
- 分层时间轮：支持大范围时间
- 最小堆：少量定时器使用堆

### 7.3 跨平台优化

- 使用平台特定API：epoll/kqueue/IOCP
- 避免select：select有最大文件描述符限制
- 零拷贝：sendfile/mmap（可选）

## 8. 线程模型

### 8.1 单线程模型

```
┌─────────────────────────────────┐
│   EventLoop Thread (Single)    │
│                                │
│   ┌──────────────────────┐      │
│   │   Event Loop         │      │
│   └──────────┬───────────┘      │
│              │                  │
│   ┌──────────┴───────────┐      │
│   │   Callbacks          │      │
│   └──────────────────────┘      │
└─────────────────────────────────┘
```

### 8.2 多线程模型

```
┌─────────────┐  ┌─────────────┐  ┌─────────────┐
│ EventLoop 1 │  │ EventLoop 2 │  │ EventLoop N │
└──────┬──────┘  └──────┬──────┘  └──────┬──────┘
       │                  │                  │
       └──────────────────┼──────────────────┘
                          │
                   ┌──────┴──────┐
                   │ Load Balance │
                   └─────────────┘
```

## 9. 测试策略

### 9.1 单元测试

```c
void test_event_loop_basic(void) {
    EventLoop_t* loop = event_loop_create();
    
    int fds[2];
    pipe(fds);
    
    event_loop_add(loop, fds[0], EVENT_TYPE_READ, on_read, loop);
    
    write(fds[1], "test", 4);
    
    event_loop_run_once(loop, 100);
    
    event_loop_destroy(loop);
    close(fds[0]);
    close(fds[1]);
}
```

### 9.2 性能测试

```c
void test_event_loop_performance(void) {
    EventLoop_t* loop = event_loop_create();
    
    // 创建大量socket
    const int CONNECTIONS = 10000;
    int fds[CONNECTIONS];
    
    for (int i = 0; i < CONNECTIONS; ++i) {
        fds[i] = create_socket();
        event_loop_add(loop, fds[i], EVENT_TYPE_READ, on_read, loop);
    }
    
    uint64_t start = platform_get_current_time_us();
    
    // 运行事件循环
    event_loop_run(loop);
    
    uint64_t elapsed = platform_get_current_time_us() - start;
    printf("Processed %d events in %lu us\n", CONNECTIONS, elapsed);
    
    event_loop_destroy(loop);
}
```

## 10. 未来扩展

### 10.1 计划功能

- IOUring支持（Linux）
- 边缘触发模式（ET）
- 优先级事件
- 事件过滤

### 10.2 性能优化

- 事件批处理
- 无锁队列
- SIMD优化
- CPU亲和性
