# AsyncNetwork 模块设计文档

## 1. 模块概述

**模块名称**：AsyncNetwork  
**所属层级**：Engine Layer  
**文件路径**：`src/engine/include/async_network.h`, `src/engine/src/async_network.c`  
**职责**：提供ASIO风格的异步网络，基于EventLoop

### 1.1 设计目标

- 异步I/O：完全异步的读写操作
- ASIO风格：类似Boost.Asio的API设计
- 高性能：零拷贝，批量操作
- 易用性：回调式接口，简单直观
- 跨平台：支持TCP/UDP，IPv4/IPv6

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 异步连接 | 异步TCP连接，支持超时 |
| 异步读写 | 异步发送/接收数据 |
| 连接管理 | 连接生命周期管理 |
| 协议抽象 | 支持自定义协议 |
| 事件回调 | 连接、接收、发送、错误事件 |

## 2. 数据结构设计

### 2.1 网络地址

```c
typedef struct NetAddress {
    uint8_t family;      // AF_INET / AF_INET6
    uint16_t port;       // 端口号
    uint8_t ip[16];      // IP地址（IPv4或IPv6）
} NetAddress_t;
```

### 2.2 连接信息

```c
typedef struct Connection {
    uint64_t conn_id;          // 连接ID
    int fd;                     // 文件描述符
    NetAddress_t local_addr;   // 本地地址
    NetAddress_t remote_addr;  // 远程地址
    ConnectionState_t state;   // 连接状态
    time_t last_active;        // 最后活动时间
    void* user_data;           // 用户数据
    uint64_t send_bytes;       // 已发送字节
    uint64_t recv_bytes;       // 已接收字节
} Connection_t;

typedef enum ConnectionState {
    CONN_STATE_CONNECTING,
    CONN_STATE_CONNECTED,
    CONN_STATE_DISCONNECTED,
    CONN_STATE_ERROR
} ConnectionState_t;
```

### 2.3 回调类型

```c
typedef void (*ConnectCallback)(uint64_t conn_id, int result, void* user_data);
typedef void (*ReceiveCallback)(uint64_t conn_id, const ByteBuffer_t* buffer, void* user_data);
typedef void (*SendCallback)(uint64_t conn_id, int result, void* user_data);
typedef void (*DisconnectCallback)(uint64_t conn_id, int reason, void* user_data);
```

### 2.4 异步网络

```c
typedef struct AsyncNetwork {
    EventLoop_t* event_loop;       // 事件循环
    ConnectionManager_t* conn_mgr; // 连接管理器
    ProtocolCodec_t* codec;        // 协议编解码器
    
    // 回调函数
    ConnectCallback on_connect;
    ReceiveCallback on_receive;
    SendCallback on_send;
    DisconnectCallback on_disconnect;
    void* callback_user_data;
    
    // 统计信息
    uint64_t total_connections;
    uint64_t active_connections;
    uint64_t total_sent;
    uint64_t total_received;
    
    // 配置
    uint32_t max_connections;
    bool enable_ipv6;
} AsyncNetwork_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建异步网络（使用默认配置）
AsyncNetwork_t* async_network_create(void);

// 创建异步网络（使用事件循环）
AsyncNetwork_t* async_network_create_with_loop(EventLoop_t* event_loop);

// 销毁异步网络
void async_network_destroy(AsyncNetwork_t* network);
```

### 3.2 服务器接口

```c
// 启动服务器
int async_network_start_server(AsyncNetwork_t* network,
                                const char* host,
                                uint16_t port);

// 停止服务器
int async_network_stop_server(AsyncNetwork_t* network);

// 获取服务器状态
bool async_network_is_running(const AsyncNetwork_t* network);
```

### 3.3 客户端接口

```c
// 异步连接
uint64_t async_network_connect(AsyncNetwork_t* network,
                               const char* host,
                               uint16_t port,
                               ConnectCallback callback,
                               void* user_data);

// 断开连接
int async_network_disconnect(AsyncNetwork_t* network, uint64_t conn_id);

// 关闭所有连接
int async_network_disconnect_all(AsyncNetwork_t* network);
```

### 3.4 发送接口

```c
// 异步发送（带回调）
int async_network_send(AsyncNetwork_t* network,
                         uint64_t conn_id,
                         const void* data,
                         size_t size,
                         SendCallback callback,
                         void* user_data);

// 异步发送（Buffer）
int async_network_send_buffer(AsyncNetwork_t* network,
                                uint64_t conn_id,
                                const ByteBuffer_t* buffer,
                                SendCallback callback,
                                void* user_data);

// 批量发送
int async_network_send_batch(AsyncNetwork_t* network,
                               const uint64_t* conn_ids,
                               const void** data,
                               const size_t* sizes,
                               uint32_t count);
```

### 3.5 配置接口

```c
// 设置最大连接数
int async_network_set_max_connections(AsyncNetwork_t* network, uint32_t max);

// 设置回调
void async_network_set_connect_callback(AsyncNetwork_t* network, ConnectCallback cb);
void async_network_set_receive_callback(AsyncNetwork_t* network, ReceiveCallback cb);
void async_network_set_send_callback(AsyncNetwork_t* network, SendCallback cb);
void async_network_set_disconnect_callback(AsyncNetwork_t* network, DisconnectCallback cb);

// 设置协议编解码器
int async_network_set_codec(AsyncNetwork_t* network, ProtocolCodec_t* codec);
```

### 3.6 统计接口

```c
// 获取统计信息
typedef struct AsyncNetworkStats {
    uint64_t total_connections;    // 总连接数
    uint64_t active_connections;   // 活跃连接数
    uint64_t total_sent;           // 总发送字节数
    uint64_t total_received;       // 总接收字节数
    uint64_t send_errors;         // 发送错误数
    uint64_t recv_errors;         // 接收错误数
} AsyncNetworkStats_t;

AsyncNetworkStats_t async_network_get_stats(AsyncNetwork_t* network);

// 重置统计
void async_network_reset_stats(AsyncNetwork_t* network);
```

## 4. 架构设计

### 4.1 AsyncNetwork模块架构

```
┌─────────────────────────────────────────────────┐
│              AsyncNetwork Module            │
├─────────────────────────────────────────────────┤
│  Server API                                    │
│  - start_server()                             │
│  - stop_server()                              │
├─────────────────────────────────────────────────┤
│  Client API                                    │
│  - connect()                                   │
│  - disconnect()                                │
├─────────────────────────────────────────────────┤
│  Send/Receive API                              │
│  - send() / send_buffer()                      │
│  - receive callback                            │
├─────────────────────────────────────────────────┤
│  Connection Management                          │
│  - add/remove connection                       │
│  - get connection info                          │
├─────────────────────────────────────────────────┤
│  Callback System                               │
│  - connect callback                            │
│  - receive callback                            │
│  - send callback                               │
│  - disconnect callback                         │
└─────────────────────────────────────────────────┘
            ↓
┌─────────────────────────────────────────────────┐
│         EventLoop Module                       │
└─────────────────────────────────────────────────┘
```

### 4.2 连接流程

```
Client                Server (EventLoop)
   │                          │
   │ async_connect()        │
   │ ────────────────────> │
   │                          │ create socket
   │                          │ non-blocking connect
   │                          │ add to event loop
   │                          │
   │                          │ connection in progress
   │                          │
   │                          │ connect event (EINPROGRESS)
   │                          │ getsockopt(SO_ERROR)
   │                          │
   │ on_connect(result)     │
   │ <──────────────────────│
   │                          │
   │ async_send()           │
   │ ────────────────────> │
   │                          │ write event (EPOLLOUT)
   │                          │
   │ on_send(result)        │
   │ <──────────────────────│
```

### 4.3 数据接收流程

```
Server (EventLoop)         Application
       │                         │
       │ receive event          │
       │ (EPOLLIN)              │
       │                         │
       │ read()                 │
       │                         │
       │ on_receive(buffer)     │
       │ ────────────────────> │
       │                         │ process message
       │                         │
       │                         │ continue
       │                         │
       │ <────────────────────── │
```

## 5. 实现细节

### 5.1 服务器启动

```c
int async_network_start_server(AsyncNetwork_t* network,
                                const char* host,
                                uint16_t port) {
    // 创建监听socket
    int listen_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (listen_fd < 0) {
        return -1;
    }
    
    // 设置socket选项
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // 绑定地址
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr(host);
    addr.sin_port = htons(port);
    
    bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(listen_fd, 128);
    
    // 添加到事件循环
    event_loop_add(network->event_loop, listen_fd, EVENT_TYPE_READ,
                 on_accept, network);
    
    network->running = true;
    return 0;
}
```

### 5.2 接受连接

```c
static void on_accept(EventContext_t* ctx, EventType_t events) {
    AsyncNetwork_t* network = (AsyncNetwork_t*)ctx->user_data;
    
    // 接受连接
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    int client_fd = accept(ctx->fd, (struct sockaddr*)&client_addr, &addr_len);
    if (client_fd < 0) {
        return;
    }
    
    // 设置非阻塞
    int flags = fcntl(client_fd, F_GETFL, 0);
    fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);
    
    // 创建连接对象
    Connection_t* conn = create_connection(client_fd, &client_addr);
    
    // 添加到连接管理器
    connection_manager_add(network->conn_mgr, conn);
    
    // 添加到事件循环
    event_loop_add(network->event_loop, client_fd,
                 EVENT_TYPE_READ | EVENT_TYPE_WRITE,
                 on_connection_event, conn);
    
    // 触发连接回调
    if (network->on_connect) {
        network->on_connect(conn->conn_id, 0, network->callback_user_data);
    }
    
    // 更新统计
    network->total_connections++;
    network->active_connections++;
}
```

### 5.3 异步发送

```c
int async_network_send(AsyncNetwork_t* network,
                         uint64_t conn_id,
                         const void* data,
                         size_t size,
                         SendCallback callback,
                         void* user_data) {
    // 获取连接
    Connection_t* conn = connection_manager_get(network->conn_mgr, conn_id);
    if (!conn) {
        return -1;
    }
    
    // 创建发送上下文
    SendContext_t* send_ctx = malloc(sizeof(SendContext_t));
    send_ctx->data = malloc(size);
    memcpy(send_ctx->data, data, size);
    send_ctx->size = size;
    send_ctx->offset = 0;
    send_ctx->callback = callback;
    send_ctx->user_data = user_data;
    
    // 注册写事件
    event_loop_add(network->event_loop, conn->fd, EVENT_TYPE_WRITE,
                 on_write_ready, send_ctx);
    
    return 0;
}

static void on_write_ready(EventContext_t* ctx, EventType_t events) {
    SendContext_t* send_ctx = (SendContext_t*)ctx->user_data;
    
    // 发送数据
    ssize_t sent = send(ctx->fd,
                      (char*)send_ctx->data + send_ctx->offset,
                      send_ctx->size - send_ctx->offset,
                      0);
    
    if (sent < 0) {
        // 发送失败
        if (send_ctx->callback) {
            send_ctx->callback(-1, send_ctx->user_data);
        }
        free(send_ctx->data);
        free(send_ctx);
        return;
    }
    
    send_ctx->offset += sent;
    
    if (send_ctx->offset == send_ctx->size) {
        // 全部发送完成
        if (send_ctx->callback) {
            send_ctx->callback(0, send_ctx->user_data);
        }
        free(send_ctx->data);
        free(send_ctx);
        
        // 移除写事件
        event_loop_modify(ctx->fd, EVENT_TYPE_READ);
    }
}
```

### 5.4 数据接收

```c
static void on_connection_event(EventContext_t* ctx, EventType_t events) {
    Connection_t* conn = (Connection_t*)ctx->user_data;
    
    if (events & EVENT_TYPE_READ) {
        // 接收数据
        char buffer[8192];
        ssize_t received = recv(ctx->fd, buffer, sizeof(buffer), 0);
        
        if (received <= 0) {
            // 连接关闭或错误
            handle_disconnect(conn);
            return;
        }
        
        // 创建ByteBuffer
        ByteBuffer_t* bb = byte_buffer_create();
        byte_buffer_write(bb, buffer, received);
        
        // 更新统计
        conn->recv_bytes += received;
        
        // 触发接收回调
        if (network->on_receive) {
            network->on_receive(conn->conn_id, bb,
                                network->callback_user_data);
        }
    }
    
    if (events & EVENT_TYPE_WRITE) {
        // 可以发送数据（暂不处理）
    }
    
    if (events & EVENT_TYPE_ERROR) {
        // 连接错误
        handle_disconnect(conn);
    }
}
```

## 6. 使用示例

### 6.1 服务器示例

```c
#include "async_network.h"

void on_connect(uint64_t conn_id, int result, void* user_data) {
    if (result == 0) {
        printf("Client connected: %lu\n", conn_id);
    } else {
        printf("Connection failed: %lu, error=%d\n", conn_id, result);
    }
}

void on_receive(uint64_t conn_id, const ByteBuffer_t* buffer, void* user_data) {
    printf("Received %zu bytes from %lu\n",
           byte_buffer_size(buffer), conn_id);
    
    // 回显数据
    async_network_send_buffer((AsyncNetwork_t*)user_data,
                               conn_id, buffer, NULL, NULL);
}

void on_disconnect(uint64_t conn_id, int reason, void* user_data) {
    printf("Client disconnected: %lu, reason=%d\n", conn_id, reason);
}

int main(void) {
    // 创建异步网络
    AsyncNetwork_t* network = async_network_create();
    
    // 设置回调
    async_network_set_connect_callback(network, on_connect);
    async_network_set_receive_callback(network, on_receive);
    async_network_set_disconnect_callback(network, on_disconnect);
    
    // 启动服务器
    async_network_start_server(network, "0.0.0.0", 8080);
    
    // 运行事件循环
    EventLoop_t* loop = network->event_loop;
    event_loop_run(loop);
    
    // 清理
    async_network_destroy(network);
    return 0;
}
```

### 6.2 客户端示例

```c
void on_connect(uint64_t conn_id, int result, void* user_data) {
    if (result == 0) {
        printf("Connected to server: %lu\n", conn_id);
        
        // 发送数据
        const char* message = "Hello, Server!";
        async_network_send((AsyncNetwork_t*)user_data, conn_id,
                           message, strlen(message), NULL, NULL);
    } else {
        printf("Connection failed: %d\n", result);
    }
}

void on_receive(uint64_t conn_id, const ByteBuffer_t* buffer, void* user_data) {
    printf("Received: %.*s\n",
           (int)byte_buffer_size(buffer),
           (char*)byte_buffer_data(buffer));
}

int main(void) {
    // 创建异步网络
    AsyncNetwork_t* network = async_network_create();
    
    // 设置回调
    async_network_set_connect_callback(network, on_connect);
    async_network_set_receive_callback(network, on_receive);
    
    // 连接服务器
    async_network_connect(network, "127.0.0.1", 8080, on_connect, network);
    
    // 运行事件循环
    EventLoop_t* loop = network->event_loop;
    event_loop_run(loop);
    
    // 清理
    async_network_destroy(network);
    return 0;
}
```

### 6.3 批量发送

```c
void on_send(uint64_t conn_id, int result, void* user_data) {
    if (result == 0) {
        printf("Sent to %lu: success\n", conn_id);
    } else {
        printf("Sent to %lu: failed\n", conn_id);
    }
}

int main(void) {
    AsyncNetwork_t* network = async_network_create();
    async_network_start_server(network, "0.0.0.0", 8080);
    
    // 等待几个连接
    sleep(2);
    
    // 批量发送
    const int COUNT = 100;
    uint64_t conn_ids[COUNT];
    void* data[COUNT];
    size_t sizes[COUNT];
    
    for (int i = 0; i < COUNT; ++i) {
        conn_ids[i] = i + 1;  // 假设有连接1-100
        data[i] = strdup("Hello");
        sizes[i] = 6;
    }
    
    async_network_send_batch(network, conn_ids, data, sizes, COUNT);
    
    // 清理
    event_loop_run(network->event_loop);
    async_network_destroy(network);
    return 0;
}
```

## 7. 性能优化

### 7.1 零拷贝

- 使用ByteBuffer避免数据拷贝
- 直接从socket读取到ByteBuffer
- 批量发送减少系统调用

### 7.2 批量操作

- 批量发送：多个连接的多个消息
- 批量接收：一次接收多个数据包
- 累积发送：积累一定量后发送

### 7.3 连接复用

- 连接池：复用TCP连接
- Keep-Alive：保持连接活跃
- 心跳检测：检测死连接

### 7.4 事件循环优化

- 批量处理：一次处理多个事件
- 边缘触发：减少不必要的唤醒
- 优先级事件：重要事件优先处理

## 8. 错误处理

### 8.1 错误码

```c
typedef enum NetworkError {
    NETWORK_ERROR_SUCCESS = 0,
    NETWORK_ERROR_INVALID_PARAM = -1,
    NETWORK_ERROR_NOT_RUNNING = -2,
    NETWORK_ERROR_CONNECTION_FAILED = -3,
    NETWORK_ERROR_SEND_FAILED = -4,
    NETWORK_ERROR_RECV_FAILED = -5,
    NETWORK_ERROR_TIMEOUT = -6,
    NETWORK_ERROR_CLOSED = -7
} NetworkError_t;
```

### 8.2 错误处理策略

- 连接失败：触发disconnect回调
- 发送失败：触发send callback返回错误
- 接收失败：触发disconnect回调
- 超时：自动关闭连接

## 9. 测试策略

### 9.1 单元测试

```c
void test_async_network_basic(void) {
    AsyncNetwork_t* network = async_network_create();
    
    assert(network != NULL);
    assert(network->event_loop != NULL);
    
    async_network_destroy(network);
}
```

### 9.2 性能测试

```c
void test_async_network_throughput(void) {
    AsyncNetwork_t* network = async_network_create();
    async_network_start_server(network, "127.0.0.1", 8080);
    
    // 创建多个客户端连接
    const int CLIENTS = 100;
    // ... 创建连接 ...
    
    // 测量吞吐量
    uint64_t start = platform_get_current_time_ms();
    
    // 发送大量数据
    // ... 发送数据 ...
    
    uint64_t elapsed = platform_get_current_time_ms() - start;
    printf("Throughput: %f MB/s\n",
           total_bytes / (elapsed / 1000.0) / (1024 * 1024));
    
    async_network_destroy(network);
}
```

## 10. 未来扩展

### 10.1 计划功能

- UDP支持：UDP协议支持
- WebSocket：WebSocket协议支持
- SSL/TLS：加密连接
- HTTP/2：HTTP/2协议支持
- QUIC：QUIC传输协议

### 10.2 性能优化

- io_uring：Linux io_uring支持
- DPDK：零拷贝网络
- RDMA：远程直接内存访问
- SIMD优化：批量数据处理
