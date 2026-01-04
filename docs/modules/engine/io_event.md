# IOEvent 模块设计文档

## 1. 模块概述

**模块名称**：IOEvent
**所属层级**：Engine Layer
**文件路径**：`src/engine/include/io_event.h`, `src/engine/src/io_event.c`
**职责**：提供I/O事件抽象，支持事件驱动

### 1.1 设计目标

- 事件抽象：统一的I/O事件接口
- 平台独立：抽象epoll/kqueue/IOCP
- 高性能：高效事件通知
- 类型安全：强类型事件
- 易用性：简洁的API设计

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 事件创建 | 创建I/O事件 |
| 事件监听 | 监听Socket事件 |
| 事件获取 | 获取事件 |
| 事件处理 | 处理事件回调 |

## 2. 数据结构设计

### 2.1 事件类型

```c
typedef enum EventType {
    EVENT_TYPE_READ = 1,        // 可读
    EVENT_TYPE_WRITE = 2,       // 可写
    EVENT_TYPE_ERROR = 4,       // 错误
    EVENT_TYPE_HANGUP = 8,      // 关闭
    EVENT_TYPE_ACCEPT = 16      // 新连接（监听Socket）
} EventType_t;
```

### 2.2 事件

```c
typedef struct IOEvent {
    int fd;                      // 文件描述符（Socket）
    EventType_t events;          // 事件类型
    void* user_data;             // 用户数据
    uint64_t timestamp;         // 时间戳
} IOEvent_t;
```

### 2.3 事件回调

```c
typedef void (*EventCallback)(const IOEvent_t* event, void* user_data);
```

### 2.4 I/O事件器

```c
typedef struct IOEventLoop {
#ifdef _WIN32
    HANDLE iocp;                // IOCP句柄
    HANDLE port;                 // 完成端口
#else
    int epfd;                   // epoll文件描述符
    int kq;                     // kqueue文件描述符
#endif

    // 事件集合
    HashMap_t* events;          // fd -> IOEvent
    int max_events;             // 最大事件数

    volatile bool running;
    Mutex_t mutex;
} IOEventLoop_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建I/O事件器
IOEventLoop_t* io_event_loop_create(void);

// 销毁I/O事件器
void io_event_loop_destroy(IOEventLoop_t* loop);
```

### 3.2 事件管理

```c
// 添加Socket监听
int io_event_loop_add(IOEventLoop_t* loop,
                       int fd,
                       EventType_t events,
                       EventCallback callback,
                       void* user_data);

// 修改事件监听
int io_event_loop_mod(IOEventLoop_t* loop,
                       int fd,
                       EventType_t events);

// 移除Socket监听
int io_event_loop_del(IOEventLoop_t* loop, int fd);
```

### 3.3 事件处理

```c
// 等待事件（阻塞）
int io_event_loop_wait(IOEventLoop_t* loop,
                       IOEvent_t* events,
                       int max_events,
                       int timeout_ms);

// 等待事件（超时）
int io_event_loop_wait_timeout(IOEventLoop_t* loop,
                                 IOEvent_t* events,
                                 int max_events,
                                 int timeout_ms);

// 处理所有事件
int io_event_loop_process(IOEventLoop_t* loop,
                          int max_events,
                          int timeout_ms);
```

### 3.4 事件器控制

```c
// 启动事件器
int io_event_loop_start(IOEventLoop_t* loop);

// 停止事件器
void io_event_loop_stop(IOEventLoop_t* loop);

// 检查事件器是否运行
bool io_event_loop_is_running(const IOEventLoop_t* loop);
```

### 3.5 统计信息

```c
// 获取事件器统计信息
typedef struct IOEventLoopStats {
    int event_count;           // 事件数量
    int max_events;            // 最大事件数
    uint64_t total_events;     // 总事件数
    uint64_t total_errors;     // 总错误数
} IOEventLoopStats_t;

IOEventLoopStats_t io_event_loop_get_stats(const IOEventLoop_t* loop);
```

## 4. 架构设计

### 4.1 IOEvent模块架构

```
┌─────────────────────────────────────────┐
│              IOEvent Module              │
├─────────────────────────────────────────┤
│  Event Loop                            │
│  - create/destroy                        │
│  - add/mod/del                          │
│  - wait/process                         │
├─────────────────────────────────────────┤
│  Platform Abstraction                   │
│  - epoll (Linux）                       │
│  - kqueue (macOS/BSD）                  │
│  - IOCP (Windows）                       │
├─────────────────────────────────────────┤
│  Event Management                       │
│  - event callbacks                      │
│  - event tracking                      │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
epoll/kqueue/IOCP  HashMap
```

### 4.2 事件循环流程

```
Event Loop
        │
        │ wait()
        │
        ├─────────────────────┐
        │  Platform API              │
        │  ├─> epoll_wait()       │
        │  ├─> kevent()           │
        │  └─> GetQueuedCompletionStatus()
        │
        ├─────────────────────┤
        │  Events Ready              │
        │  └─> [Event1, Event2, ...]
        │
        ├─────────────────────┐
        │  Process Events            │
        │  ├─> Get Event 1         │
        │  │   └─> callback(event1) │
        │  ├─> Get Event 2         │
        │  │   └─> callback(event2) │
        │  └─> ...                  │
        │
        └─────────────────────> Loop
```

### 4.3 事件监听流程

```
1. Add Socket to Event Loop
        │
        ├─> Register fd with events (READ|WRITE)
        │     ├─> epoll_ctl(ADD, fd, events)
        │     ├─> kevent(ADD, fd, events)
        │     └─> CreateIoCompletionPort() + BindIoCompletionCallback()
        │
        └─> Store callback and user_data

2. Event Occurs
        │
        └─> OS notifies Event Loop

3. Wait returns
        │
        └─> Get ready events

4. Process Events
        │
        ├─> For each event:
        │     ├─> Find callback
        │     └─> callback(event)

5. Clean Up
        │
        └─> Remove Socket: del(fd)
```

## 5. 实现细节

### 5.1 平台抽象

```c
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE event_fd_t;
    #define INVALID_EVENT_FD NULL
#else
    #include <sys/epoll.h>
    #include <sys/types.h>
    #include <sys/event.h>
    #include <unistd.h>
    typedef int event_fd_t;
    #define INVALID_EVENT_FD -1
#endif
```

### 5.2 创建事件器

```c
IOEventLoop_t* io_event_loop_create(void) {
    IOEventLoop_t* loop = malloc(sizeof(IOEventLoop_t));
    if (!loop) return NULL;

    memset(loop, 0, sizeof(IOEventLoop_t));

    loop->max_events = 1024;

#ifdef _WIN32
    // 创建IOCP
    loop->iocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    if (!loop->iocp) {
        free(loop);
        return NULL;
    }

    loop->port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    if (!loop->port) {
        CloseHandle(loop->iocp);
        free(loop);
        return NULL;
    }
#else
    // 创建epoll/kqueue
    #ifdef __linux__
        loop->epfd = epoll_create1(0);
        if (loop->epfd < 0) {
            free(loop);
            return NULL;
        }
    #elif defined(__APPLE__) || defined(__FreeBSD__)
        loop->kq = kqueue();
        if (loop->kq < 0) {
            free(loop);
            return NULL;
        }
    #else
        #error "Unsupported platform"
    #endif
#endif

    // 创建事件哈希表
    loop->events = hash_map_create();

    // 创建互斥锁
    mutex_init(&loop->mutex);

    return loop;
}
```

### 5.3 添加Socket监听

```c
int io_event_loop_add(IOEventLoop_t* loop,
                       int fd,
                       EventType_t events,
                       EventCallback callback,
                       void* user_data) {
    if (!loop || fd < 0) return -1;

    mutex_lock(&loop->mutex);

#ifdef _WIN32
    // Windows: 使用IOCP
    HANDLE handle = (HANDLE)_get_osfhandle(fd);
    if (!CreateIoCompletionPort(handle, loop->iocp, 0, 0)) {
        mutex_unlock(&loop->mutex);
        return -1;
    }

    // 设置异步模式
    u_long mode = 1;  // 异步模式
    ioctlsocket((SOCKET)fd, FIONBIO, &mode);
#else
    // Linux: 使用epoll
    #ifdef __linux__
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.events = events;
    ev.data.fd = fd;

    if (epoll_ctl(loop->epfd, EPOLL_CTL_ADD, fd, &ev) != 0) {
        mutex_unlock(&loop->mutex);
        return -1;
    }
    #elif defined(__APPLE__) || defined(__FreeBSD__)
    struct kevent kev;
    EV_SET(&kev, fd, events, 0, 0, 0);

    if (kevent(loop->kq, &kev, 1, NULL, 0, NULL) != 0) {
        mutex_unlock(&loop->mutex);
        return -1;
    }
    #endif
#endif

    // 保存事件信息
    IOEvent_t* io_event = malloc(sizeof(IOEvent_t));
    if (!io_event) {
        mutex_unlock(&loop->mutex);
        return -1;
    }

    io_event->fd = fd;
    io_event->events = events;
    io_event->callback = callback;
    io_event->user_data = user_data;
    io_event->timestamp = platform_get_current_time_us();

    // 添加到哈希表
    hash_map_put(loop->events, format("%d", fd), io_event);

    loop->event_count++;

    mutex_unlock(&loop->mutex);

    return 0;
}
```

### 5.4 等待事件

```c
int io_event_loop_wait(IOEventLoop_t* loop,
                       IOEvent_t* events,
                       int max_events,
                       int timeout_ms) {
    if (!loop || !events || max_events <= 0) return -1;

    int event_count = 0;

#ifdef _WIN32
    // Windows: IOCP
    DWORD timeout = (timeout_ms < 0) ? INFINITE : timeout_ms;
    DWORD num_bytes;
    ULONG_PTR completion_key;
    LPOVERLAPPED_ENTRY overlapped = NULL;

    BOOL result = GetQueuedCompletionStatus(
        loop->iocp, &num_bytes, &completion_key,
        &overlapped, timeout);

    if (result && overlapped) {
        // 创建IO事件
        IOEvent_t* io_event = (IOEvent_t*)overlapped->hEvent;
        if (io_event && event_count < max_events) {
            events[event_count] = *io_event;
            events[event_count].timestamp = platform_get_current_time_us();
            event_count++;
        }
    }
#else
    // Linux: epoll
    #ifdef __linux__
    struct epoll_event epoll_events[max_events];

    int timeout = (timeout_ms < 0) ? -1 : timeout_ms;
    int ready = epoll_wait(loop->epfd, epoll_events, max_events, timeout);

    for (int i = 0; i < ready; i++) {
        struct epoll_event* ev = &epoll_events[i];

        // 获取事件信息
        IOEvent_t* io_event = hash_map_get(loop->events,
                                             format("%d", ev->data.fd));
        if (!io_event) continue;

        // 创建事件
        events[event_count] = *io_event;
        events[event_count].events = ev->events;
        events[event_count].timestamp = platform_get_current_time_us();
        event_count++;
    }
    #elif defined(__APPLE__) || defined(__FreeBSD__)
    struct kevent kevents[max_events];

    struct timespec timeout_ts;
    if (timeout_ms >= 0) {
        timeout_ts.tv_sec = timeout_ms / 1000;
        timeout_ts.tv_nsec = (timeout_ms % 1000) * 1000000;
    }

    int ready = kevent(loop->kq, NULL, 0, kevents, max_events, &timeout_ts);

    for (int i = 0; i < ready; i++) {
        struct kevent* kev = &kevents[i];

        // 获取事件信息
        IOEvent_t* io_event = hash_map_get(loop->events,
                                             format("%d", kev->ident));
        if (!io_event) continue;

        // 创建事件
        events[event_count] = *io_event;
        events[event_count].events = kev->filter;
        events[event_count].timestamp = platform_get_current_time_us();
        event_count++;
    }
    #endif
#endif

    return event_count;
}
```

### 5.5 处理事件

```c
int io_event_loop_process(IOEventLoop_t* loop,
                          int max_events,
                          int timeout_ms) {
    if (!loop) return -1;

    IOEvent_t events[max_events];

    // 等待事件
    int event_count = io_event_loop_wait(loop, events, max_events, timeout_ms);
    if (event_count <= 0) {
        return event_count;
    }

    // 处理事件
    for (int i = 0; i < event_count; i++) {
        IOEvent_t* event = &events[i];

        // 查找回调
        IOEvent_t* io_event = hash_map_get(loop->events,
                                             format("%d", event->fd));
        if (!io_event || !io_event->callback) {
            continue;
        }

        // 调用回调
        io_event->callback(event, io_event->user_data);
    }

    return event_count;
}
```

### 5.6 移除Socket监听

```c
int io_event_loop_del(IOEventLoop_t* loop, int fd) {
    if (!loop || fd < 0) return -1;

    mutex_lock(&loop->mutex);

#ifdef _WIN32
    // Windows: 关闭完成端口
    // 实际IOCP中，通过CloseHandle清理
#else
    // Linux: epoll
    #ifdef __linux__
    if (epoll_ctl(loop->epfd, EPOLL_CTL_DEL, fd, NULL) != 0) {
        mutex_unlock(&loop->mutex);
        return -1;
    }
    #elif defined(__APPLE__) || defined(__FreeBSD__)
    struct kevent kev;
    EV_SET(&kev, fd, EV_DELETE | EV_DISABLE, 0, 0, 0);

    if (kevent(loop->kq, &kev, 1, NULL, 0, NULL) != 0) {
        mutex_unlock(&loop->mutex);
        return -1;
    }
    #endif
#endif

    // 移除事件信息
    IOEvent_t* io_event = hash_map_remove(loop->events,
                                            format("%d", fd));
    if (io_event) {
        free(io_event);
    }

    loop->event_count--;

    mutex_unlock(&loop->mutex);

    return 0;
}
```

### 5.7 销毁事件器

```c
void io_event_loop_destroy(IOEventLoop_t* loop) {
    if (!loop) return;

#ifdef _WIN32
    // Windows: 关闭IOCP
    if (loop->iocp) {
        CloseHandle(loop->iocp);
    }
    if (loop->port) {
        CloseHandle(loop->port);
    }
#else
    // Linux: 关闭epoll/kqueue
    #ifdef __linux__
    if (loop->epfd >= 0) {
        close(loop->epfd);
    }
    #elif defined(__APPLE__) || defined(__FreeBSD__)
    if (loop->kq >= 0) {
        close(loop->kq);
    }
    #endif
#endif

    // 销毁事件哈希表
    if (loop->events) {
        // 释放所有事件
        HashMapIterator_t* iter = hash_map_iterator_create(loop->events);
        const char* key;
        IOEvent_t* io_event;

        while (hash_map_iterator_next(iter, &key, (void**)&io_event)) {
            if (io_event) {
                free(io_event);
            }
        }

        hash_map_iterator_destroy(iter);
        hash_map_destroy(loop->events);
    }

    free(loop);
}
```

## 6. 使用示例

### 6.1 TCP服务器

```c
#include "io_event.h"
#include "socket.h"

void on_accept(const IOEvent_t* event, void* user_data) {
    printf("New connection on fd %d\n", event->fd);

    // 接受连接
    Socket_t* client_sock = socket_accept((Socket_t*)user_data);
    if (!client_sock) {
        printf("Failed to accept connection\n");
        return;
    }

    // 添加客户端到事件循环
    io_event_loop_add(event->loop,
                      socket_get_fd(client_sock),
                      EVENT_TYPE_READ | EVENT_TYPE_ERROR,
                      on_client_data,
                      client_sock);
}

void on_client_data(const IOEvent_t* event, void* user_data) {
    Socket_t* client_sock = (Socket_t*)user_data;

    if (event->events & EVENT_TYPE_ERROR) {
        printf("Error on client socket fd %d\n", event->fd);

        // 移除客户端
        io_event_loop_del(event->loop, event->fd);
        socket_close(client_sock);
        socket_destroy(client_sock);
        return;
    }

    if (event->events & EVENT_TYPE_READ) {
        // 接收数据
        char buffer[1024];
        int received = socket_recv(client_sock, buffer, sizeof(buffer));

        if (received <= 0) {
            // 连接关闭
            printf("Client disconnected fd %d\n", event->fd);

            io_event_loop_del(event->loop, event->fd);
            socket_close(client_sock);
            socket_destroy(client_sock);
            return;
        }

        printf("Received %d bytes from client fd %d\n", received, event->fd);

        // 发送回显
        socket_send(client_sock, buffer, received);
    }
}

int main(void) {
    // 创建服务器Socket
    Socket_t* server_sock = socket_create(SOCKET_TYPE_TCP);
    NetAddress_t addr = net_address_ipv4(127, 0, 0, 1, 8080);

    socket_bind(server_sock, &addr);
    socket_listen(server_sock, 128);

    // 创建事件循环
    IOEventLoop_t* loop = io_event_loop_create();

    // 添加监听Socket
    io_event_loop_add(loop,
                      socket_get_fd(server_sock),
                      EVENT_TYPE_READ | EVENT_TYPE_ERROR,
                      on_accept,
                      server_sock);

    printf("Server running on port 8080\n");

    // 事件循环
    while (1) {
        io_event_loop_process(loop, 32, 1000);
    }

    // 清理
    io_event_loop_destroy(loop);
    socket_close(server_sock);
    socket_destroy(server_sock);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 边缘触发：减少事件重复
- 事件聚合：减少系统调用
- 批量处理：处理多个事件
- 内存复用：复用事件结构

### 7.2 性能考虑

- 事件延迟：<1ms
- 事件吞吐：>100K事件/s
- 内存占用：~100KB（1024个事件）
- 可扩展性：支持数万个Socket

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：保护事件哈希表
- 无锁读取：事件处理时无锁读取
- 线程安全：支持多线程添加/移除

## 9. 测试策略

### 9.1 单元测试

```c
void test_io_event_loop_basic(void) {
    IOEventLoop_t* loop = io_event_loop_create();
    assert(loop != NULL);

    // 创建测试Socket
    Socket_t* sock = socket_create(SOCKET_TYPE_TCP);
    assert(sock != NULL);

    // 添加到事件循环
    int result = io_event_loop_add(loop,
                                   socket_get_fd(sock),
                                   EVENT_TYPE_READ,
                                   test_callback,
                                   sock);
    assert(result == 0);

    // 移除
    io_event_loop_del(loop, socket_get_fd(sock));

    io_event_loop_destroy(loop);
    socket_close(sock);
    socket_destroy(sock);
}
```

### 9.2 性能测试

```c
void test_io_event_loop_performance(void) {
    IOEventLoop_t* loop = io_event_loop_create();

    // 创建多个Socket
    const int SOCKET_COUNT = 1000;
    Socket_t* sockets[SOCKET_COUNT];

    for (int i = 0; i < SOCKET_COUNT; i++) {
        sockets[i] = socket_create(SOCKET_TYPE_TCP);

        io_event_loop_add(loop,
                          socket_get_fd(sockets[i]),
                          EVENT_TYPE_READ,
                          test_callback,
                          sockets[i]);
    }

    // 性能测试
    uint64_t start = platform_get_current_time_us();

    IOEvent_t events[32];
    int total_events = 0;

    for (int i = 0; i < 1000; i++) {
        int count = io_event_loop_wait(loop, events, 32, 0);
        total_events += count;
    }

    uint64_t elapsed = platform_get_current_time_us() - start;

    printf("Processed %d events in %lu us (%.0f events/sec)\n",
           total_events, elapsed, (double)total_events / (elapsed / 1000000.0));

    // 清理
    for (int i = 0; i < SOCKET_COUNT; i++) {
        io_event_loop_del(loop, socket_get_fd(sockets[i]));
        socket_close(sockets[i]);
        socket_destroy(sockets[i]);
    }

    io_event_loop_destroy(loop);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 定时器事件：支持定时器事件
- 信号事件：支持信号处理
- 用户事件：支持自定义事件
- 事件过滤：事件过滤规则

### 10.2 性能优化

- 事件优先级：优先级事件
- 事件批处理：批量回调
- 无锁队列：无锁事件队列
- NUMA感知：NUMA架构优化
