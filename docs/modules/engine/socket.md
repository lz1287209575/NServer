# Socket 模块设计文档

## 1. 模块概述

**模块名称**：Socket
**所属层级**：Engine Layer
**文件路径**：`src/engine/include/socket.h`, `src/engine/src/socket.c`
**职责**：提供Socket封装，支持TCP/UDP

### 1.1 设计目标

- 跨平台：支持Windows/Linux/macOS
- 协议支持：TCP和UDP
- 非阻塞模式：支持异步I/O
- 地址抽象：统一的地址结构
- 错误处理：完善的错误处理

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| Socket创建 | 创建TCP/UDP Socket |
| 连接管理 | 连接/监听/关闭 |
| 数据收发 | 发送/接收数据 |
| 选项设置 | 设置Socket选项 |
| 地址操作 | 绑定/获取地址 |

## 2. 数据结构设计

### 2.1 Socket类型

```c
typedef enum SocketType {
    SOCKET_TYPE_TCP = 0,         // TCP
    SOCKET_TYPE_UDP = 1,         // UDP
} SocketType_t;
```

### 2.2 Socket状态

```c
typedef enum SocketState {
    SOCKET_STATE_CLOSED,        // 已关闭
    SOCKET_STATE_LISTENING,      // 监听中
    SOCKET_STATE_CONNECTING,    // 连接中
    SOCKET_STATE_CONNECTED,     // 已连接
    SOCKET_STATE_ERROR          // 错误
} SocketState_t;
```

### 2.3 网络地址

```c
typedef struct NetAddress {
    uint8_t addr_bytes[16];    // IP地址（IPv4: 4字节，IPv6: 16字节）
    uint16_t port;            // 端口
    bool is_ipv4;              // 是否IPv4
} NetAddress_t;
```

### 2.4 Socket

```c
typedef struct Socket {
    int fd;                      // Socket文件描述符
    SocketType_t type;          // Socket类型
    SocketState_t state;       // Socket状态
    NetAddress_t local_addr;   // 本地地址
    NetAddress_t remote_addr; // 远程地址

    // Socket选项
    bool non_blocking;         // 非阻塞模式
    bool reuse_addr;           // 地址复用
    bool keep_alive;           // 保活
    int recv_buffer_size;      // 接收缓冲区大小
    int send_buffer_size;      // 发送缓冲区大小

    void* user_data;            // 用户数据
} Socket_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建Socket
Socket_t* socket_create(SocketType_t type);

// 创建Socket（指定选项）
Socket_t* socket_create_ex(SocketType_t type,
                                 bool non_blocking,
                                 bool reuse_addr);

// 销毁Socket
void socket_destroy(Socket_t* sock);
```

### 3.2 连接管理

```c
// 绑定地址
int socket_bind(Socket_t* sock, const NetAddress_t* addr);

// 监听
int socket_listen(Socket_t* sock, int backlog);

// 连接（阻塞）
int socket_connect(Socket_t* sock, const NetAddress_t* addr);

// 连接（非阻塞）
int socket_connect_async(Socket_t* sock, const NetAddress_t* addr);

// 关闭Socket
void socket_close(Socket_t* sock);

// 关闭Socket（优雅关闭）
void socket_shutdown(Socket_t* sock, int how);
```

### 3.3 接受连接

```c
// 接受连接（阻塞）
Socket_t* socket_accept(Socket_t* sock);

// 接受连接（非阻塞）
Socket_t* socket_accept_async(Socket_t* sock);

// 获取Socket文件描述符
int socket_get_fd(const Socket_t* sock);
```

### 3.4 数据收发

```c
// 发送数据
int socket_send(Socket_t* sock, const void* data, size_t len);

// 发送数据（指定标志）
int socket_send_flags(Socket_t* sock, const void* data, size_t len, int flags);

// 接收数据
int socket_recv(Socket_t* sock, void* buffer, size_t len);

// 接收数据（指定标志）
int socket_recv_flags(Socket_t* sock, void* buffer, size_t len, int flags);

// 发送到指定地址（UDP）
int socket_sendto(Socket_t* sock, const void* data, size_t len,
                   const NetAddress_t* dest_addr);

// 从指定地址接收（UDP）
int socket_recvfrom(Socket_t* sock, void* buffer, size_t len,
                     NetAddress_t* src_addr);
```

### 3.5 选项设置

```c
// 设置非阻塞模式
int socket_set_non_blocking(Socket_t* sock, bool non_block);

// 设置地址复用
int socket_set_reuse_addr(Socket_t* sock, bool reuse);

// 设置保活
int socket_set_keep_alive(Socket_t* sock, bool keep_alive);

// 设置接收缓冲区大小
int socket_set_recv_buffer_size(Socket_t* sock, int size);

// 设置发送缓冲区大小
int socket_set_send_buffer_size(Socket_t* sock, int size);
```

### 3.6 地址操作

```c
// 创建IPv4地址
NetAddress_t net_address_ipv4(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                             uint16_t port);

// 创建IPv6地址
NetAddress_t net_address_ipv6(const uint8_t* addr, uint16_t port);

// 从字符串创建地址
NetAddress_t net_address_from_string(const char* addr_str, uint16_t port);

// 转换为字符串
char* net_address_to_string(const NetAddress_t* addr);

// 获取本地地址
NetAddress_t socket_get_local_addr(const Socket_t* sock);

// 获取远程地址
NetAddress_t socket_get_remote_addr(const Socket_t* sock);
```

### 3.7 Socket状态

```c
// 获取Socket状态
SocketState_t socket_get_state(const Socket_t* sock);

// 获取Socket类型
SocketType_t socket_get_type(const Socket_t* sock);

// 检查Socket是否有效
bool socket_is_valid(const Socket_t* sock);
```

### 3.8 错误处理

```c
// 获取最后一个错误
int socket_get_last_error(void);

// 将错误码转换为字符串
const char* socket_error_to_string(int error_code);
```

## 4. 架构设计

### 4.1 Socket模块架构

```
┌─────────────────────────────────────────┐
│              Socket Module             │
├─────────────────────────────────────────┤
│  Socket Management                     │
│  - create/destroy                       │
│  - bind/listen/connect                 │
│  - accept/close/shutdown               │
├─────────────────────────────────────────┤
│  Data I/O                              │
│  - send/recv                           │
│  - sendto/recvfrom                     │
├─────────────────────────────────────────┤
│  Options                                │
│  - non_blocking/reuse_addr              │
│  - keep_alive/buffer_size              │
├─────────────────────────────────────────┤
│  Address                                │
│  - create_from_string                   │
│  - to_string                           │
│  - get_local/remote_addr               │
├─────────────────────────────────────────┤
│  State Management                       │
│  - get_state/type/is_valid            │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
Platform API  Error Handling
（WinSock/POSIX）
```

### 4.2 TCP服务器流程

```
1. Create Socket (TCP)
        │
        ↓
2. Bind Address
        │
        ↓
3. Listen
        │
        ↓
4. Accept Loop
        │     ├─> Accept()
        │     │     └─> Create new client socket
        │     │
        │     └─> Handle client
        │           ├─> Receive data
        │           ├─> Process data
        │           └─> Send response
        │
        └─> ...
```

### 4.3 TCP客户端流程

```
1. Create Socket (TCP)
        │
        ↓
2. Connect to Server
        │
        ↓
3. Send Request
        │
        ↓
4. Receive Response
        │
        ↓
5. Close Socket
```

### 4.4 UDP通信流程

```
Server
        │
        │ 1. Create Socket (UDP)
        │
        │ 2. Bind Address
        │
        │ 3. Recvfrom Loop
        │     └─> Receive from any client
        │        ├─> Process request
        │        └─> Sendto response

Client
        │
        │ 1. Create Socket (UDP)
        │
        │ 2. Sendto Request
        │
        │ 3. Recvfrom Response
        │
        │ 4. Close Socket
```

## 5. 实现细节

### 5.1 平台抽象

```c
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcp.h>
    typedef SOCKET socket_fd_t;
    #define INVALID_FD INVALID_SOCKET
    #define SOCKET_ERROR(x) ((x) == SOCKET_ERROR)
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <fcntl.h>
    typedef int socket_fd_t;
    #define INVALID_FD -1
    #define SOCKET_ERROR(x) ((x) < 0)
#endif

// 初始化WinSock（Windows）
#ifdef _WIN32
static int winsock_initialized = 0;
static int init_winsock(void) {
    if (winsock_initialized) return 0;

    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        return -1;
    }

    winsock_initialized = 1;
    return 0;
}

static void cleanup_winsock(void) {
    if (winsock_initialized) {
        WSACleanup();
        winsock_initialized = 0;
    }
}
#else
static int init_winsock(void) { return 0; }
static void cleanup_winsock(void) { }
#endif
```

### 5.2 创建Socket

```c
Socket_t* socket_create(SocketType_t type) {
    return socket_create_ex(type, false, false);
}

Socket_t* socket_create_ex(SocketType_t type,
                                 bool non_blocking,
                                 bool reuse_addr) {
    // 初始化WinSock（Windows）
    if (init_winsock() != 0) {
        return NULL;
    }

    Socket_t* sock = malloc(sizeof(Socket_t));
    if (!sock) return NULL;

    memset(sock, 0, sizeof(Socket_t));

    // 创建Socket
    int domain = AF_INET;
    int sock_type = (type == SOCKET_TYPE_TCP) ? SOCK_STREAM : SOCK_DGRAM;
    int protocol = 0;

    sock->fd = socket(domain, sock_type, protocol);
    if (SOCKET_ERROR(sock->fd)) {
        free(sock);
        return NULL;
    }

    sock->type = type;
    sock->state = SOCKET_STATE_CLOSED;

    // 设置非阻塞模式
    if (non_blocking) {
        if (socket_set_non_blocking(sock, true) != 0) {
            socket_close(sock);
            free(sock);
            return NULL;
        }
    }

    // 设置地址复用
    if (reuse_addr) {
        if (socket_set_reuse_addr(sock, true) != 0) {
            socket_close(sock);
            free(sock);
            return NULL;
        }
    }

    return sock;
}
```

### 5.3 绑定地址

```c
int socket_bind(Socket_t* sock, const NetAddress_t* addr) {
    if (!sock || !addr || !socket_is_valid(sock)) {
        return -1;
    }

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));

    sa.sin_family = addr->is_ipv4 ? AF_INET : AF_INET6;
    sa.sin_port = htons(addr->port);

    if (addr->is_ipv4) {
        memcpy(&sa.sin_addr, addr->addr_bytes, 4);
    } else {
        memcpy(&sa.sin_addr, addr->addr_bytes, 16);
    }

    if (bind(sock->fd, (struct sockaddr*)&sa, sizeof(sa)) != 0) {
        sock->state = SOCKET_STATE_ERROR;
        return -1;
    }

    // 保存本地地址
    sock->local_addr = *addr;

    return 0;
}
```

### 5.4 监听

```c
int socket_listen(Socket_t* sock, int backlog) {
    if (!sock || !socket_is_valid(sock)) return -1;
    if (sock->type != SOCKET_TYPE_TCP) return -1;

    if (listen(sock->fd, backlog) != 0) {
        sock->state = SOCKET_STATE_ERROR;
        return -1;
    }

    sock->state = SOCKET_STATE_LISTENING;

    return 0;
}
```

### 5.5 连接

```c
int socket_connect(Socket_t* sock, const NetAddress_t* addr) {
    if (!sock || !addr || !socket_is_valid(sock)) return -1;
    if (sock->type != SOCKET_TYPE_TCP) return -1;

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));

    sa.sin_family = addr->is_ipv4 ? AF_INET : AF_INET6;
    sa.sin_port = htons(addr->port);

    if (addr->is_ipv4) {
        memcpy(&sa.sin_addr, addr->addr_bytes, 4);
    } else {
        memcpy(&sa.sin_addr, addr->addr_bytes, 16);
    }

    if (connect(sock->fd, (struct sockaddr*)&sa, sizeof(sa)) != 0) {
        sock->state = SOCKET_STATE_ERROR;
        return -1;
    }

    sock->remote_addr = *addr;
    sock->state = SOCKET_STATE_CONNECTED;

    return 0;
}
```

### 5.6 接受连接

```c
Socket_t* socket_accept(Socket_t* sock) {
    if (!sock || !socket_is_valid(sock)) return NULL;
    if (sock->type != SOCKET_TYPE_TCP) return NULL;

    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    int client_fd = accept(sock->fd,
                             (struct sockaddr*)&client_addr,
                             &addr_len);
    if (SOCKET_ERROR(client_fd)) {
        return NULL;
    }

    // 创建客户端Socket
    Socket_t* client_sock = malloc(sizeof(Socket_t));
    if (!client_sock) {
#ifdef _WIN32
        closesocket(client_fd);
#else
        close(client_fd);
#endif
        return NULL;
    }

    memset(client_sock, 0, sizeof(Socket_t));

    client_sock->fd = client_fd;
    client_sock->type = SOCKET_TYPE_TCP;
    client_sock->state = SOCKET_STATE_CONNECTED;

    // 保存客户端地址
    client_sock->remote_addr.is_ipv4 = true;
    memcpy(client_sock->remote_addr.addr_bytes,
           &client_sock->sin_addr, 4);
    client_sock->remote_addr.port = ntohs(client_sock->sin_port);

    return client_sock;
}
```

### 5.7 发送数据

```c
int socket_send(Socket_t* sock, const void* data, size_t len) {
    if (!sock || !data || len == 0 || !socket_is_valid(sock)) return -1;

#ifdef _WIN32
    int sent = send(sock->fd, (const char*)data, (int)len, 0);
#else
    ssize_t sent = send(sock->fd, data, len, 0);
#endif

    if (SOCKET_ERROR(sent)) {
        return -1;
    }

    return (int)sent;
}
```

### 5.8 接收数据

```c
int socket_recv(Socket_t* sock, void* buffer, size_t len) {
    if (!sock || !buffer || len == 0 || !socket_is_valid(sock)) return -1;

#ifdef _WIN32
    int received = recv(sock->fd, (char*)buffer, (int)len, 0);
#else
    ssize_t received = recv(sock->fd, buffer, len, 0);
#endif

    if (SOCKET_ERROR(received)) {
        return -1;
    }

    if (received == 0) {
        // 连接关闭
        return 0;
    }

    return (int)received;
}
```

### 5.9 设置非阻塞

```c
int socket_set_non_blocking(Socket_t* sock, bool non_block) {
    if (!sock) return -1;

#ifdef _WIN32
    u_long mode = non_block ? 1 : 0;
    if (ioctlsocket(sock->fd, FIONBIO, &mode) != 0) {
        return -1;
    }
#else
    int flags = fcntl(sock->fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }

    if (non_block) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

    if (fcntl(sock->fd, F_SETFL, flags) < 0) {
        return -1;
    }
#endif

    sock->non_blocking = non_block;
    return 0;
}
```

### 5.10 关闭Socket

```c
void socket_close(Socket_t* sock) {
    if (!sock) return;

    if (sock->fd != INVALID_FD) {
#ifdef _WIN32
        shutdown(sock->fd, SD_BOTH);
        closesocket(sock->fd);
#else
        shutdown(sock->fd, SHUT_RDWR);
        close(sock->fd);
#endif

        sock->fd = INVALID_FD;
    }

    sock->state = SOCKET_STATE_CLOSED;
}
```

### 5.11 地址操作

```c
NetAddress_t net_address_ipv4(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                             uint16_t port) {
    NetAddress_t addr;
    addr.is_ipv4 = true;
    addr.addr_bytes[0] = a;
    addr.addr_bytes[1] = b;
    addr.addr_bytes[2] = c;
    addr.addr_bytes[3] = d;
    addr.port = port;
    return addr;
}

NetAddress_t net_address_from_string(const char* addr_str, uint16_t port) {
    NetAddress_t addr;
    memset(&addr, 0, sizeof(addr));

    // 简单的IPv4解析
    if (strchr(addr_str, '.') != NULL) {
        // IPv4
        addr.is_ipv4 = true;
        if (inet_pton(AF_INET, addr_str, addr.addr_bytes) != 1) {
            // 解析失败，使用默认
            addr.addr_bytes[0] = 127;
            addr.addr_bytes[1] = 0;
            addr.addr_bytes[2] = 0;
            addr.addr_bytes[3] = 1;
        }
    } else {
        // IPv6
        addr.is_ipv4 = false;
        if (inet_pton(AF_INET6, addr_str, addr.addr_bytes) != 1) {
            // 解析失败，使用默认
            memset(addr.addr_bytes, 0, 16);
            addr.addr_bytes[15] = 1;
        }
    }

    addr.port = port;

    return addr;
}
```

## 6. 使用示例

### 6.1 TCP服务器

```c
#include "socket.h"

void run_tcp_server(uint16_t port) {
    // 创建Socket
    Socket_t* server_sock = socket_create(SOCKET_TYPE_TCP);
    if (!server_sock) {
        printf("Failed to create socket\n");
        return;
    }

    // 绑定地址
    NetAddress_t addr = net_address_ipv4(127, 0, 0, 1, port);
    if (socket_bind(server_sock, &addr) != 0) {
        printf("Failed to bind\n");
        socket_destroy(server_sock);
        return;
    }

    // 监听
    if (socket_listen(server_sock, 128) != 0) {
        printf("Failed to listen\n");
        socket_destroy(server_sock);
        return;
    }

    printf("TCP server listening on port %u\n", port);

    // 接受循环
    while (1) {
        Socket_t* client_sock = socket_accept(server_sock);
        if (!client_sock) {
            printf("Failed to accept\n");
            continue;
        }

        // 处理客户端
        char buffer[1024];
        int received = socket_recv(client_sock, buffer, sizeof(buffer));

        if (received > 0) {
            printf("Received %d bytes\n", received);
            printf("Data: %.*s\n", received, buffer);

            // 发送响应
            const char* response = "Hello from server";
            socket_send(client_sock, response, strlen(response) + 1);
        }

        socket_close(client_sock);
        socket_destroy(client_sock);
    }

    socket_destroy(server_sock);
}
```

### 6.2 TCP客户端

```c
#include "socket.h"

void run_tcp_client(const char* host, uint16_t port) {
    // 创建Socket
    Socket_t* sock = socket_create(SOCKET_TYPE_TCP);
    if (!sock) {
        printf("Failed to create socket\n");
        return;
    }

    // 连接服务器
    NetAddress_t addr = net_address_from_string(host, port);
    if (socket_connect(sock, &addr) != 0) {
        printf("Failed to connect\n");
        socket_destroy(sock);
        return;
    }

    printf("Connected to %s:%u\n", host, port);

    // 发送请求
    const char* request = "Hello from client";
    socket_send(sock, request, strlen(request) + 1);

    // 接收响应
    char buffer[1024];
    int received = socket_recv(sock, buffer, sizeof(buffer));

    if (received > 0) {
        printf("Received %d bytes\n", received);
        printf("Data: %.*s\n", received, buffer);
    }

    socket_close(sock);
    socket_destroy(sock);
}
```

### 6.3 UDP服务器

```c
#include "socket.h"

void run_udp_server(uint16_t port) {
    // 创建Socket
    Socket_t* sock = socket_create(SOCKET_TYPE_UDP);
    if (!sock) {
        printf("Failed to create socket\n");
        return;
    }

    // 绑定地址
    NetAddress_t addr = net_address_ipv4(127, 0, 0, 1, port);
    if (socket_bind(sock, &addr) != 0) {
        printf("Failed to bind\n");
        socket_destroy(sock);
        return;
    }

    printf("UDP server listening on port %u\n", port);

    // 接收循环
    while (1) {
        char buffer[1024];
        NetAddress_t client_addr;

        int received = socket_recvfrom(sock, buffer, sizeof(buffer), &client_addr);

        if (received > 0) {
            printf("Received %d bytes from %u.%u.%u.%u:%u\n",
                   received,
                   client_addr.addr_bytes[0],
                   client_addr.addr_bytes[1],
                   client_addr.addr_bytes[2],
                   client_addr.addr_bytes[3],
                   client_addr.port);
            printf("Data: %.*s\n", received, buffer);

            // 发送响应
            const char* response = "Echo from server";
            socket_sendto(sock, response, strlen(response) + 1, &client_addr);
        }
    }

    socket_destroy(sock);
}
```

## 7. 性能优化

### 7.1 优化策略

- 非阻塞I/O：避免阻塞等待
- 地址复用：快速重启
- 缓冲区调整：优化网络性能
- 零拷贝：直接操作缓冲区

### 7.2 性能考虑

- TCP连接开销：~1-10ms
- UDP连接开销：无
- 数据传输开销：~1μs/KB
- 吞吐量：TCP ~100MB/s，UDP ~1000MB/s

## 8. 线程安全

### 8.1 并发模型

- 每个线程独立Socket
- 避免共享Socket
- 使用原子操作统计

## 9. 测试策略

### 9.1 单元测试

```c
void test_socket_basic(void) {
    Socket_t* sock = socket_create(SOCKET_TYPE_TCP);
    assert(sock != NULL);
    assert(socket_is_valid(sock));

    socket_close(sock);
    assert(!socket_is_valid(sock));

    socket_destroy(sock);
}
```

### 9.2 集成测试

```c
void test_socket_tcp_echo(void) {
    // 创建服务器
    Socket_t* server = socket_create(SOCKET_TYPE_TCP);
    NetAddress_t addr = net_address_ipv4(127, 0, 0, 1, 12345);
    socket_bind(server, &addr);
    socket_listen(server, 5);

    // 创建客户端
    Socket_t* client = socket_create(SOCKET_TYPE_TCP);
    socket_connect(client, &addr);

    // 客户端发送
    const char* msg = "Test message";
    socket_send(client, msg, strlen(msg) + 1);

    // 服务器接受
    Socket_t* server_client = socket_accept(server);
    char buffer[1024];
    int received = socket_recv(server_client, buffer, sizeof(buffer));

    assert(received == strlen(msg) + 1);
    assert(strcmp(buffer, msg) == 0);

    // 清理
    socket_close(server_client);
    socket_close(server);
    socket_close(client);
}
```

## 10. 未来扩展

### 10.1 计划功能

- SSL/TLS支持：加密通信
- IPv6完整支持：IPv6地址解析
- 端口扫描：端口扫描工具
- 连接池：连接复用

### 10.2 性能优化

- 零拷贝I/O：直接内存访问
- 批量操作：批量发送/接收
- 连接复用：连接池
- 负载均衡：多Socket分发
