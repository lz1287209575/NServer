# WinSock 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: WinSock（Windows Socket封装）
- **模块层次**: Engine Layer（引擎层）
- **依赖模块**: 
  - EventLoop（事件循环）
  - Logger（日志系统）
- **被依赖模块**: 
  - AsyncNetwork（异步网络）
  - ConnectionManager（连接管理）
  - Socket（Socket封装）

### 1.2 设计目标
- 提供Windows Socket API的跨平台封装
- 实现高性能异步I/O（IOCP）
- 支持Socket事件通知
- 与EventLoop无缝集成
- 提供与Linux epoll和io_uring一致的接口

### 1.3 核心功能
- Socket创建和配置
- 异步I/O操作（基于IOCP）
- 事件通知机制
- 连接管理
- 缓冲区管理
- 性能监控

## 2. 数据结构设计

### 2.1 WinSockConfig（配置）
```c
typedef struct WinSockConfig {
    bool enable_iocp;             // 启用IOCP
    int iocp_threads;             // IOCP线程数
    int buffer_size;              // 缓冲区大小
    int max_connections;          // 最大连接数
    bool enable_reuse_addr;       // 地址重用
    bool enable_keep_alive;       // 保活
    int keep_alive_time;          // 保活时间
    int keep_alive_interval;      // 保活间隔
} WinSockConfig;
```

### 2.2 WinSockOpType（操作类型）
```c
typedef enum WinSockOpType {
    WINSOCK_OP_ACCEPT,            // 接受连接
    WINSOCK_OP_CONNECT,           // 连接
    WINSOCK_OP_RECV,              // 接收数据
    WINSOCK_OP_SEND,              // 发送数据
    WINSOCK_OP_RECV_FROM,         // 接收UDP数据
    WINSOCK_OP_SEND_TO,           // 发送UDP数据
    WINSOCK_OP_DISCONNECT         // 断开连接
} WinSockOpType;
```

### 2.3 WinSockRequest（请求）
```c
typedef struct WinSockRequest {
    WinSockOpType op_type;
    SOCKET socket;
    WSAOVERLAPPED overlapped;
    WSABUF buffer;
    void* user_data;
    uint64_t sequence_number;
    int flags;
    struct sockaddr* addr;
    socklen_t* addrlen;
} WinSockRequest;
```

### 2.4 WinSockCompletion（完成）
```c
typedef struct WinSockCompletion {
    DWORD bytes_transferred;       // 传输字节数
    DWORD error;                  // 错误码
    void* user_data;              // 用户数据
    WinSockOpType op_type;        // 操作类型
    int64_t completion_time;      // 完成时间
} WinSockCompletion;
```

### 2.5 WinSockBuffer（缓冲区）
```c
typedef struct WinSockBuffer {
    WSABUF wsabuf;                // WSABUF结构
    void* data;                   // 数据指针
    size_t size;                  // 大小
    bool is_in_use;               // 是否在使用中
    int64_t last_used_time;       // 最后使用时间
} WinSockBuffer;
```

### 2.6 WinSockStats（统计）
```c
typedef struct WinSockStats {
    uint64_t total_accepts;
    uint64_t total_connects;
    uint64_t total_recvs;
    uint64_t total_sends;
    uint64_t bytes_received;
    uint64_t bytes_sent;
    uint64_t failed_operations;
    double avg_latency_ms;
    uint64_t active_connections;
} WinSockStats;
```

### 2.7 WinSock（WinSock实例）
```c
typedef struct WinSock {
    HANDLE iocp_handle;           // IOCP句柄
    WinSockConfig config;
    WinSockBuffer* buffers;
    int buffer_count;
    mutex_t mutex;
    WinSockStats stats;
    bool is_initialized;
} WinSock;
```

### 2.8 WinSockCallback（回调）
```c
typedef void (*winsock_completion_callback_t)(WinSockCompletion* completion, void* user_data);
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 初始化WinSock
int winsock_init(WinSock* ws, WinSockConfig* config);

// 销毁WinSock
int winsock_destroy(WinSock* ws);

// 检查是否可用（仅在Windows上可用）
bool winsock_is_available();

// 启动Windows Sockets
int winsock_startup();

// 停止Windows Sockets
int winsock_cleanup();
```

### 3.2 Socket操作
```c
// 创建Socket
SOCKET winsock_socket_create(int domain, int type, int protocol);

// 关闭Socket
int winsock_socket_close(SOCKET socket);

// 绑定Socket
int winsock_socket_bind(SOCKET socket, const struct sockaddr* addr, socklen_t addrlen);

// 监听Socket
int winsock_socket_listen(SOCKET socket, int backlog);

// 连接Socket
int winsock_socket_connect(SOCKET socket, const struct sockaddr* addr, socklen_t addrlen);
```

### 3.3 异步操作
```c
// 异步接受连接
int winsock_async_accept(WinSock* ws, SOCKET listen_socket,
                           struct sockaddr* addr, socklen_t* addrlen,
                           void* user_data, winsock_completion_callback_t callback);

// 异步连接
int winsock_async_connect(WinSock* ws, SOCKET socket,
                           const struct sockaddr* addr, socklen_t addrlen,
                           void* user_data, winsock_completion_callback_t callback);

// 异步接收数据
int winsock_async_recv(WinSock* ws, SOCKET socket, void* buffer, size_t size,
                        void* user_data, winsock_completion_callback_t callback);

// 异步发送数据
int winsock_async_send(WinSock* ws, SOCKET socket, const void* buffer, size_t size,
                        void* user_data, winsock_completion_callback_t callback);

// 异步接收UDP数据
int winsock_async_recv_from(WinSock* ws, SOCKET socket, void* buffer, size_t size,
                              struct sockaddr* addr, socklen_t* addrlen,
                              void* user_data, winsock_completion_callback_t callback);

// 异步发送UDP数据
int winsock_async_send_to(WinSock* ws, SOCKET socket, const void* buffer, size_t size,
                            const struct sockaddr* addr, socklen_t addrlen,
                            void* user_data, winsock_completion_callback_t callback);
```

### 3.4 IOCP管理
```c
// 创建IOCP
HANDLE winsock_create_iocp(int concurrency);

// 关闭IOCP
int winsock_close_iocp(HANDLE iocp_handle);

// 关联Socket到IOCP
int winsock_associate_iocp(SOCKET socket, HANDLE iocp_handle, ULONG_PTR completion_key);

// 启动IOCP工作线程
int winsock_start_iocp_threads(WinSock* ws);

// 停止IOCP工作线程
int winsock_stop_iocp_threads(WinSock* ws);
```

### 3.5 缓冲区管理
```c
// 分配缓冲区
WinSockBuffer* winsock_alloc_buffer(WinSock* ws, size_t size);

// 释放缓冲区
int winsock_free_buffer(WinSock* ws, WinSockBuffer* buffer);

// 预分配缓冲区池
int winsock_prealloc_buffers(WinSock* ws, int count, size_t size);

// 获取空闲缓冲区
WinSockBuffer* winsock_get_free_buffer(WinSock* ws);
```

### 3.6 统计和监控
```c
// 获取统计信息
int winsock_get_stats(WinSock* ws, WinSockStats* stats);

// 重置统计信息
int winsock_reset_stats(WinSock* ws);

// 获取活动连接数
int winsock_get_active_connections(WinSock* ws);

// 获取错误信息
const char* winsock_error_string(int error_code);
```

### 3.7 集成EventLoop
```c
// 创建WinSock事件循环
event_loop_t* winsock_create_event_loop(WinSock* ws);

// 添加WinSock到事件循环
int winsock_add_to_event_loop(event_loop_t* loop, WinSock* ws);

// 从事件循环移除WinSock
int winsock_remove_from_event_loop(event_loop_t* loop, WinSock* ws);
```

## 4. 架构设计

### 4.1 WinSock架构图
```
┌─────────────────────────────────────────────────────────┐
│                  WinSock Module                           │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │         WinSock Instance                     │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • IOCP Handle                              │        │
│  │  • Configuration                            │        │
│  │  • Buffer Pool                              │        │
│  │  • Statistics                              │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ manages                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       IOCP (I/O Completion Ports)           │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Port Handle                             │        │
│  │  • Completion Queue                        │        │
│  │  • Worker Threads                          │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ processes completions                       │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Worker Threads                        │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Worker 1                                   │        │
│  │  Worker 2                                   │        │
│  │  Worker 3                                   │        │
│  │  ...                                        │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ gets from queue                            │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Completion Queue                      │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Completion Packets                       │        │
│  │  • User Data                               │        │
│  │  • Error Codes                             │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ invokes                                     │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Completion Callbacks                  │        │
│  │  • User Callbacks                           │        │
│  │  • Statistics Update                       │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Buffer Pool                           │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Buffer 1, Buffer 2, Buffer 3, ...          │        │
│  │  • Pre-allocated buffers                   │        │
│  │  • Reusable buffers                        │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • EventLoop (Event Loop Integration)                   │
│  • Logger (Logging)                                     │
│  • Windows Sockets 2.2+ (WinSock API)                 │
└─────────────────────────────────────────────────────────┘
```

### 4.2 异步I/O流程图
```
Async I/O Operation
         │
         ▼
┌──────────────────────┐
│  Create WinSock      │
│  Request             │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Allocate Buffer    │
│  (from pool)         │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Fill Request       │
│  • Set op type      │
│  • Set socket       │
│  • Set buffer       │
│  • Set user_data    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Submit to IOCP     │
│  (WSARecv/WSASend)    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Statistics  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  IOCP Processes     │
│  I/O Operation      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Completion Ready   │
│  (completion packet) │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Worker Thread      │
│  (dequeues packet)   │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Process Completion │
│  • Update stats     │
│  • Invoke callback  │
└──────────────────────┘
         │
         ▼
    Success
```

### 4.3 EventLoop集成流程图
```
WinSock + EventLoop Integration
         │
         ▼
┌──────────────────────┐
│  Initialize WinSock │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create IOCP        │
│  Worker Threads     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create WinSock      │
│  Event Source       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Register with      │
│  EventLoop           │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  EventLoop Iteration │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Check Completion    │
│  Queue               │
└──────────────────────┘
         │
         │ completions?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Process All        │
│  Completions         │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Invoke Callbacks    │
└──────────────────────┘
         │
         ▼
    Loop
```

## 5. 实现细节

### 5.1 初始化WinSock
- 调用`WSAStartup()`初始化Windows Sockets
- 创建IOCP句柄
- 启动工作线程
- 预分配缓冲区池

### 5.2 异步操作
- 使用`WSASend()`和`WSARecv()`进行异步I/O
- 使用`WSAConnect()`进行异步连接
- 使用`WSAAccept()`进行异步接受
- 使用`WSASendTo()`和`WSARecvFrom()`进行UDP操作

### 5.3 IOCP管理
- 创建IOCP句柄：`CreateIoCompletionPort()`
- 关联Socket到IOCP：`CreateIoCompletionPort(socket, iocp_handle, ...)`
- 工作线程获取完成：`GetQueuedCompletionStatus()`
- 释放IOCP：`CloseHandle(iocp_handle)`

### 5.4 缓冲区管理
- 预分配缓冲区池
- 使用对象池管理
- 重用缓冲区减少分配开销
- 支持自定义缓冲区大小

### 5.5 完成处理
- 工作线程等待完成事件
- 从IOCP队列获取完成包
- 解析完成包并调用回调
- 更新统计信息

### 5.6 错误处理
- 检查`GetLastError()`获取错误码
- 使用`WSAGetLastError()`获取Socket错误
- 提供错误信息字符串转换
- 优雅处理部分完成情况

### 5.7 内存管理
- WinSockRequest使用ArenaAllocator分配
- 缓冲区使用预分配池
- 工作线程栈空间优化
- 避免内存碎片

## 6. 使用示例

### 6.1 初始化WinSock
```c
// 创建配置
WinSockConfig config;
config.enable_iocp = true;
config.iocp_threads = 4;
config.buffer_size = 65536;
config.max_connections = 10000;
config.enable_reuse_addr = true;
config.enable_keep_alive = true;

// 初始化WinSock
WinSock ws;
int result = winsock_init(&ws, &config);
if (result != 0) {
    // 初始化失败
}
```

### 6.2 异步接受连接
```c
// 完成回调
void on_accept_complete(WinSockCompletion* completion, void* user_data) {
    if (completion->error != 0) {
        printf("Accept failed: %d\n", completion->error);
        return;
    }
    printf("Accepted connection, socket: %d\n", completion->user_data);
    // 处理新连接
}

// 提交接受操作
struct sockaddr_in client_addr;
socklen_t client_len = sizeof(client_addr);
SOCKET listen_socket = /* ... */;
void* user_data = (void*)(intptr_t)listen_socket;

int result = winsock_async_accept(&ws, listen_socket,
                                     (struct sockaddr*)&client_addr, &client_len,
                                     user_data, on_accept_complete);
```

### 6.3 异步发送数据
```c
// 完成回调
void on_send_complete(WinSockCompletion* completion, void* user_data) {
    if (completion->error != 0) {
        printf("Send failed: %d\n", completion->error);
    } else {
        printf("Sent %lu bytes\n", completion->bytes_transferred);
    }
}

// 提交发送操作
const char* data = "Hello, World!";
size_t size = strlen(data);
SOCKET socket = /* ... */;

int result = winsock_async_send(&ws, socket, data, size,
                                  user_data, on_send_complete);
```

### 6.4 创建监听Socket
```c
// 创建Socket
SOCKET listen_socket = winsock_socket_create(AF_INET, SOCK_STREAM, IPPROTO_TCP);
if (listen_socket == INVALID_SOCKET) {
    // 创建失败
}

// 配置Socket
int reuse = 1;
setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse));

// 绑定
struct sockaddr_in addr;
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = INADDR_ANY;
addr.sin_port = htons(8080);

if (winsock_socket_bind(listen_socket, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
    // 绑定失败
}

// 监听
if (winsock_socket_listen(listen_socket, SOMAXCONN) != 0) {
    // 监听失败
}

// 关联到IOCP
if (winsock_associate_iocp(listen_socket, ws.iocp_handle, 0) != 0) {
    // 关联失败
}
```

### 6.5 EventLoop集成
```c
// 启动Windows Sockets
winsock_startup();

// 初始化WinSock
WinSock ws;
winsock_init(&ws, &config);

// 创建事件循环
event_loop_t* loop = event_loop_create();

// 添加WinSock到事件循环
winsock_add_to_event_loop(loop, &ws);

// 运行事件循环
event_loop_run(loop);

// 清理
winsock_remove_from_event_loop(loop, &ws);
event_loop_destroy(loop);
winsock_destroy(&ws);
winsock_cleanup();
```

## 7. 性能优化

### 7.1 IOCP优化
- 合理设置工作线程数
- 使用CPU亲和性
- 批量处理完成事件
- 减少上下文切换

### 7.2 缓冲区优化
- 预分配缓冲区池
- 重用缓冲区
- 合理设置缓冲区大小
- 使用零拷贝技术

### 7.3 Socket优化
- 启用地址重用
- 配置保活选项
- 设置TCP_NODELAY
- 调整缓冲区大小

### 7.4 批量操作
- 批量发送数据
- 批量处理完成事件
- 减少系统调用次数

### 7.5 内存优化
- 使用内存池
- 减少内存分配
- 优化缓冲区管理

## 8. 线程安全

### 8.1 线程安全保证
- WinSock实例使用mutex保护
- 缓冲区池使用mutex保护
- 统计信息使用原子操作

### 8.2 锁策略
- 短临界区: 快速完成操作
- 细粒度锁: 缓冲区和统计独立锁
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `winsock_async_accept()` - 线程安全
- `winsock_async_send()` - 线程安全
- `winsock_get_stats()` - 线程安全（读取使用原子操作）

## 9. 测试策略

### 9.1 单元测试
- 初始化和清理
- 创建和关闭Socket
- 异步I/O操作
- 缓冲区管理

### 9.2 集成测试
- EventLoop集成
- 多线程并发
- 大量连接

### 9.3 性能测试
- 吞吐量测试
- 延迟测试
- 与Linux对比

### 9.4 压力测试
- 高I/O负载
- 大量并发连接
- 长时间运行稳定性

## 10. WinSock扩展

### 10.1 高级功能
- 支持扩展Socket选项
- 支持QoS
- 支持IPv6

### 10.2 性能优化
- NUMA优化
- 批处理优化
- 硬件加速

### 10.3 监控和调试
- 性能监控
- 调试工具
- 性能分析

### 10.4 跨平台兼容
- 提供与Linux一致的接口
- 统一错误处理
- 自动检测平台

### 10.5 未来特性
- 支持Winsock 2.3特性
- 支持RIO (Registered I/O)
- 支持UDP改进
