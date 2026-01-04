# ConnectionManager 模块设计文档

## 1. 模块概述

**模块名称**：ConnectionManager  
**所属层级**：Engine Layer  
**文件路径**：`src/engine/include/connection_manager.h`, `src/engine/src/connection_manager.c`  
**职责**：管理所有网络连接的生命周期

### 1.1 设计目标

- 连接池：复用TCP连接
- 生命周期：完整的连接状态管理
- 心跳检测：检测死连接
- 负载均衡：连接分发策略
- 统计信息：连接数量、流量统计

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 连接管理 | 创建、查找、删除、更新连接 |
| 连接池 | 复用空闲连接 |
| 心跳检测 | 定时检测死连接 |
| 负载均衡 | 轮询、随机、最少连接数策略 |
| 连接统计 | 活跃连接、总连接数、流量统计 |

## 2. 数据结构设计

### 2.1 连接对象

```c
typedef struct Connection {
    uint64_t conn_id;          // 连接ID
    int fd;                     // 文件描述符
    NetAddress_t local_addr;   // 本地地址
    NetAddress_t remote_addr;  // 远程地址
    ConnectionState_t state;   // 连接状态
    time_t connect_time;       // 连接时间
    time_t last_active;       // 最后活动时间
    uint64_t send_bytes;      // 已发送字节
    uint64_t recv_bytes;      // 已接收字节
    uint32_t heartbeat_seq;   // 心跳序列号
    void* user_data;           // 用户数据
    
    // 连接池相关
    bool in_pool;             // 是否在连接池中
    struct Connection* pool_next; // 连接池链表
} Connection_t;
```

### 2.2 连接管理器

```c
typedef struct ConnectionManager {
    EventLoop_t* event_loop;   // 事件循环
    
    HashMap_t* conn_map;      // 连接哈希表（conn_id -> Connection*）
    HashMap_t* fd_map;        // FD哈希表（fd -> conn_id）
    
    // 连接池
    Connection_t* pool_head;   // 连接池头
    uint32_t pool_size;       // 连接池大小
    uint32_t max_pool_size;   // 最大连接池大小
    
    // 心跳配置
    uint32_t heartbeat_interval;  // 心跳间隔（秒）
    uint32_t heartbeat_timeout;   // 心跳超时（秒）
    Timer_t* heartbeat_timer;     // 心跳定时器
    
    // 负载均衡
    enum LoadBalanceStrategy {
        LB_ROUND_ROBIN,
        LB_RANDOM,
        LB_LEAST_CONNECTIONS
    } lb_strategy;
    uint64_t next_round_robin;   // 轮询索引
    
    // 统计信息
    uint64_t total_connections;   // 总连接数
    uint64_t active_connections;  // 活跃连接数
    uint64_t total_sent;          // 总发送字节
    uint64_t total_received;      // 总接收字节
    
    // 配置
    uint32_t max_connections;     // 最大连接数
    uint64_t next_conn_id;        // 下一个连接ID
    
    volatile bool running;
    Mutex_t* mutex;
} ConnectionManager_t;
```

### 2.3 连接统计

```c
typedef struct ConnectionStats {
    uint64_t conn_id;          // 连接ID
    time_t connect_time;       // 连接时间
    time_t last_active;       // 最后活动时间
    uint64_t duration;         // 连接时长（秒）
    uint64_t send_bytes;      // 已发送字节
    uint64_t recv_bytes;      // 已接收字节
    uint32_t send_count;      // 发送次数
    uint32_t recv_count;      // 接收次数
} ConnectionStats_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建连接管理器
ConnectionManager_t* connection_manager_create(EventLoop_t* event_loop);

// 创建连接管理器（指定配置）
ConnectionManager_t* connection_manager_create_with_config(
    EventLoop_t* event_loop,
    const ConnectionManagerConfig_t* config);

// 销毁连接管理器
void connection_manager_destroy(ConnectionManager_t* mgr);
```

### 3.2 连接管理

```c
// 添加连接（从accept）
int connection_manager_add(ConnectionManager_t* mgr, int fd,
                               const NetAddress_t* local_addr,
                               const NetAddress_t* remote_addr);

// 移除连接
int connection_manager_remove(ConnectionManager_t* mgr, uint64_t conn_id);

// 根据ID获取连接
Connection_t* connection_manager_get(ConnectionManager_t* mgr, uint64_t conn_id);

// 根据FD获取连接ID
uint64_t connection_manager_get_conn_id(ConnectionManager_t* mgr, int fd);
```

### 3.3 连接池

```c
// 从连接池获取连接
Connection_t* connection_pool_get(ConnectionManager_t* mgr,
                                     const NetAddress_t* addr);

// 归还连接到连接池
int connection_pool_return(ConnectionManager_t* mgr, uint64_t conn_id);

// 清空连接池
void connection_pool_clear(ConnectionManager_t* mgr);
```

### 3.4 负载均衡

```c
// 设置负载均衡策略
int connection_manager_set_lb_strategy(ConnectionManager_t* mgr,
                                           enum LoadBalanceStrategy strategy);

// 获取下一个连接（用于客户端）
Connection_t* connection_manager_get_next(ConnectionManager_t* mgr);
```

### 3.5 心跳管理

```c
// 启动心跳
int connection_manager_start_heartbeat(ConnectionManager_t* mgr);

// 停止心跳
void connection_manager_stop_heartbeat(ConnectionManager_t* mgr);

// 设置心跳间隔
int connection_manager_set_heartbeat_interval(ConnectionManager_t* mgr,
                                               uint32_t interval);

// 设置心跳超时
int connection_manager_set_heartbeat_timeout(ConnectionManager_t* mgr,
                                            uint32_t timeout);
```

### 3.6 统计信息

```c
// 获取管理器统计
typedef struct ConnectionManagerStats {
    uint64_t total_connections;   // 总连接数
    uint64_t active_connections;  // 活跃连接数
    uint64_t pool_size;          // 连接池大小
    uint64_t total_sent;          // 总发送字节
    uint64_t total_received;      // 总接收字节
    double avg_duration;         // 平均连接时长
} ConnectionManagerStats_t;

ConnectionManagerStats_t connection_manager_get_stats(
    ConnectionManager_t* mgr);

// 获取连接统计
ConnectionStats_t connection_get_stats(ConnectionManager_t* mgr, uint64_t conn_id);

// 重置统计
void connection_manager_reset_stats(ConnectionManager_t* mgr);
```

### 3.7 配置接口

```c
// 设置最大连接数
int connection_manager_set_max_connections(ConnectionManager_t* mgr,
                                           uint32_t max);

// 设置最大连接池大小
int connection_manager_set_max_pool_size(ConnectionManager_t* mgr,
                                          uint32_t max_pool);

// 获取连接数
uint32_t connection_manager_get_connection_count(
    ConnectionManager_t* mgr);
```

## 4. 架构设计

### 4.1 ConnectionManager模块架构

```
┌─────────────────────────────────────────┐
│         ConnectionManager Module       │
├─────────────────────────────────────────┤
│  Connection Management                    │
│  - add/remove/get                        │
├─────────────────────────────────────────┤
│  Connection Pool                           │
│  - get/return                            │
│  - clear                                  │
├─────────────────────────────────────────┤
│  Heartbeat Manager                        │
│  - start/stop                             │
│  - check timeout                          │
├─────────────────────────────────────────┤
│  Load Balancer                            │
│  - round robin / random / least conn      │
├─────────────────────────────────────────┤
│  Statistics                               │
│  - connection stats                        │
│  - manager stats                          │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
HashMap (conn_id)  HashMap (fd)
    │                │
    │                │
┌───┴──────────┬───┴──────────┐
│  Conn 1    │  Conn 2    │  Conn N
└────────────────┴────────────────┘
```

### 4.2 连接生命周期

```
┌─────┐
│ New │
└──┬──┘
   │ add()
   ↓
┌─────────┐
│Connecting│
└──┬──────┘
   │ accept() complete
   ↓
┌─────────┐
│Connected│  ────────────>  Heartbeat Check
└──┬──────┘  │           │
   │           │  Timeout?
   │           ├─ Yes → Disconnected
   │           └── No → Continue
   │
   │  close()
   │  ──────────────>  Cleanup
   │
   ↓
┌──────────┐
│ Disconnected│
└────┬─────┘
     │ remove()
     ↓
┌──────────┐
│  Cleanup  │
└────┬─────┘
     │
     ↓
  ┌─────┐
  │ Free │
  └─────┘
```

### 4.3 连接池流程

```
Application              ConnectionManager
       │                           │
       │ connection_pool_get()     │
       │ ──────────────────────> │
       │                           │ check pool
       │                           │
       │                           │ pool empty?
       │                           ├─ No ──> create conn
       │                           │
       │ <─────────────────────── │
       │ return conn               │
       │                           │
       │ use connection             │
       │                           │
       │ connection_pool_return()   │
       │ ──────────────────────> │
       │                           │ return to pool
       │                           │
       │                           │ reuse conn
```

## 5. 实现细节

### 5.1 添加连接

```c
int connection_manager_add(ConnectionManager_t* mgr, int fd,
                               const NetAddress_t* local_addr,
                               const NetAddress_t* remote_addr) {
    mutex_lock(mgr->mutex);
    
    // 检查最大连接数
    if (mgr->active_connections >= mgr->max_connections) {
        mutex_unlock(mgr->mutex);
        return -1;
    }
    
    // 生成连接ID
    uint64_t conn_id = ++mgr->next_conn_id;
    
    // 创建连接对象
    Connection_t* conn = malloc(sizeof(Connection_t));
    if (!conn) {
        mutex_unlock(mgr->mutex);
        return -1;
    }
    
    memset(conn, 0, sizeof(Connection_t));
    conn->conn_id = conn_id;
    conn->fd = fd;
    conn->local_addr = *local_addr;
    conn->remote_addr = *remote_addr;
    conn->state = CONN_STATE_CONNECTED;
    conn->connect_time = time(NULL);
    conn->last_active = time(NULL);
    
    // 添加到哈希表
    hash_map_put(mgr->conn_map, format("%llu", conn_id), conn);
    hash_map_put(mgr->fd_map, format("%d", fd), (void*)conn_id);
    
    // 添加到事件循环
    event_loop_add(mgr->event_loop, fd,
                 EVENT_TYPE_READ | EVENT_TYPE_ERROR,
                 on_connection_event, conn);
    
    // 更新统计
    mgr->total_connections++;
    mgr->active_connections++;
    
    mutex_unlock(mgr->mutex);
    
    return 0;
}
```

### 5.2 移除连接

```c
int connection_manager_remove(ConnectionManager_t* mgr, uint64_t conn_id) {
    mutex_lock(mgr->mutex);
    
    // 从哈希表获取连接
    Connection_t* conn = connection_manager_get(mgr, conn_id);
    if (!conn) {
        mutex_unlock(mgr->mutex);
        return -1;
    }
    
    // 从哈希表移除
    hash_map_remove(mgr->conn_map, format("%llu", conn_id));
    hash_map_remove(mgr->fd_map, format("%d", conn->fd));
    
    // 从事件循环移除
    event_loop_remove(mgr->event_loop, conn->fd);
    
    // 关闭socket
    close(conn->fd);
    
    // 释放连接对象
    free(conn);
    
    // 更新统计
    mgr->active_connections--;
    
    mutex_unlock(mgr->mutex);
    
    return 0;
}
```

### 5.3 心跳检测

```c
static void heartbeat_check(void* arg) {
    ConnectionManager_t* mgr = (ConnectionManager_t*)arg;
    
    time_t now = time(NULL);
    
    mutex_lock(mgr->mutex);
    
    HashMapIterator_t iter = hash_map_iterator_create(mgr->conn_map);
    const char* key;
    Connection_t* conn;
    
    while (hash_map_iterator_next(&iter, &key, (void**)&conn)) {
        // 检查超时
        if (now - conn->last_active > mgr->heartbeat_timeout) {
            // 超时，关闭连接
            LOG_WARN("Connection %lu heartbeat timeout", conn->conn_id);
            
            uint64_t conn_id = conn->conn_id;
            
            // 临时释放锁，避免递归锁
            mutex_unlock(mgr->mutex);
            
            connection_manager_remove(mgr, conn_id);
            
            mutex_lock(mgr->mutex);
        } else {
            // 发送心跳包
            send_heartbeat(conn);
            conn->heartbeat_seq++;
        }
    }
    
    hash_map_iterator_destroy(&iter);
    
    mutex_unlock(mgr->mutex);
}
```

### 5.4 连接池操作

```c
Connection_t* connection_pool_get(ConnectionManager_t* mgr,
                                     const NetAddress_t* addr) {
    mutex_lock(mgr->mutex);
    
    // 查找匹配的连接
    Connection_t* conn = mgr->pool_head;
    while (conn) {
        if (conn->in_pool &&
            memcmp(&conn->remote_addr, addr, sizeof(NetAddress_t)) == 0) {
            // 找到匹配的连接
            conn->in_pool = false;
            
            // 从连接池移除
            if (conn->pool_prev) {
                conn->pool_prev->pool_next = conn->pool_next;
            } else {
                mgr->pool_head = conn->pool_next;
            }
            if (conn->pool_next) {
                conn->pool_next->pool_prev = conn->pool_prev;
            }
            
            mgr->pool_size--;
            
            // 验证连接有效性
            if (check_connection_valid(conn)) {
                conn->last_active = time(NULL);
                conn->state = CONN_STATE_CONNECTED;
                
                mutex_unlock(mgr->mutex);
                return conn;
            } else {
                // 连接无效，继续查找
                free(conn);
                conn = mgr->pool_head;
                continue;
            }
        }
        conn = conn->pool_next;
    }
    
    mutex_unlock(mgr->mutex);
    return NULL;  // 未找到可用连接
}
```

### 5.5 负载均衡

```c
Connection_t* connection_manager_get_next(ConnectionManager_t* mgr) {
    mutex_lock(mgr->mutex);
    
    Connection_t* conn = NULL;
    
    switch (mgr->lb_strategy) {
        case LB_ROUND_ROBIN:
            // 轮询选择
            conn = get_connection_by_round_robin(mgr);
            break;
            
        case LB_RANDOM:
            // 随机选择
            conn = get_connection_by_random(mgr);
            break;
            
        case LB_LEAST_CONNECTIONS:
            // 最少连接数
            conn = get_connection_by_least_connections(mgr);
            break;
    }
    
    mutex_unlock(mgr->mutex);
    return conn;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "connection_manager.h"

void on_connection_event(EventContext_t* ctx, EventType_t events) {
    Connection_t* conn = (Connection_t*)ctx->user_data;
    
    if (events & EVENT_TYPE_READ) {
        // 处理数据
        char buffer[8192];
        ssize_t n = recv(ctx->fd, buffer, sizeof(buffer), 0);
        if (n > 0) {
            conn->recv_bytes += n;
            conn->last_active = time(NULL);
            
            // 处理数据
            process_data(conn, buffer, n);
        }
    }
    
    if (events & EVENT_TYPE_ERROR) {
        // 连接错误
        LOG_ERROR("Connection %lu error", conn->conn_id);
        connection_manager_remove(conn->mgr, conn->conn_id);
    }
}

int main(void) {
    EventLoop_t* event_loop = event_loop_create();
    
    // 创建连接管理器
    ConnectionManager_t* mgr = connection_manager_create(event_loop);
    
    // 配置心跳
    connection_manager_set_heartbeat_interval(mgr, 30);  // 30秒
    connection_manager_set_heartbeat_timeout(mgr, 60);    // 60秒超时
    connection_manager_start_heartbeat(mgr);
    
    // 启动服务器
    async_network_start_server(network, "0.0.0.0", 8080);
    
    // 运行事件循环
    event_loop_run(event_loop);
    
    // 清理
    connection_manager_stop_heartbeat(mgr);
    connection_manager_destroy(mgr);
    event_loop_destroy(event_loop);
    
    return 0;
}
```

### 6.2 连接池使用

```c
void send_request_with_pool(ConnectionManager_t* mgr,
                           const char* host,
                           uint16_t port) {
    // 尝试从连接池获取连接
    NetAddress_t addr = resolve_address(host, port);
    Connection_t* conn = connection_pool_get(mgr, &addr);
    
    if (!conn) {
        // 连接池没有可用连接，创建新连接
        int fd = socket(AF_INET, SOCK_STREAM, 0);
        connect(fd, (struct sockaddr*)&addr, sizeof(addr));
        
        connection_manager_add(mgr, fd, NULL, &addr);
        conn = connection_manager_get(mgr, get_last_conn_id());
    }
    
    // 发送请求
    send_request(conn, "GET /api/data");
    
    // 接收响应
    char buffer[8192];
    ssize_t n = recv(conn->fd, buffer, sizeof(buffer), 0);
    
    // 处理响应
    process_response(buffer, n);
    
    // 归还连接到连接池
    connection_pool_return(mgr, conn->conn_id);
}
```

### 6.3 负载均衡示例

```c
void load_balance_example(ConnectionManager_t* mgr) {
    // 设置负载均衡策略
    connection_manager_set_lb_strategy(mgr, LB_ROUND_ROBIN);
    
    // 创建多个客户端连接
    for (int i = 0; i < 10; ++i) {
        NetAddress_t addr = resolve_address("server.example.com", 8080);
        Connection_t* conn = connection_pool_get(mgr, &addr);
        
        if (!conn) {
            conn = create_new_connection(&addr);
            connection_manager_add(mgr, conn->fd, NULL, &addr);
        }
        
        // 使用连接发送请求
        send_request(conn, format("request %d", i));
    }
    
    // 使用负载均衡分发请求
    for (int i = 0; i < 100; ++i) {
        Connection_t* conn = connection_manager_get_next(mgr);
        
        if (conn) {
            send_request(conn, format("request %d", i));
            
            // 短连接，归还到连接池
            connection_pool_return(mgr, conn->conn_id);
        }
    }
}
```

### 6.4 统计监控

```c
void monitor_connections(ConnectionManager_t* mgr) {
    while (1) {
        sleep(60);  // 每分钟
        
        ConnectionManagerStats_t stats = connection_manager_get_stats(mgr);
        
        printf("Connection Statistics:\n");
        printf("  Total: %lu\n", stats.total_connections);
        printf("  Active: %lu\n", stats.active_connections);
        printf("  Pool: %lu\n", stats.pool_size);
        printf("  Total Sent: %lu MB\n", stats.total_sent / (1024 * 1024));
        printf("  Total Recv: %lu MB\n", stats.total_received / (1024 * 1024));
        printf("  Avg Duration: %.2f min\n", stats.avg_duration / 60.0);
    }
}
```

## 7. 性能优化

### 7.1 连接池优化

- 连接复用：避免频繁创建/销毁连接
- 连接验证：从池中获取时验证连接有效性
- 池大小控制：避免过多空闲连接

### 7.2 心跳优化

- 批量检测：一次检测所有连接
- 延迟检测：避免频繁检测
- 自适应超时：根据网络状况调整

### 7.3 内存优化

- 连接对象池：复用Connection对象
- 哈希表优化：快速查找连接
- 避免拷贝：使用指针引用

### 7.4 锁优化

- 细粒度锁：连接级别的锁
- 读多写少：读写锁（可选）
- 无锁读：原子操作读取统计

## 8. 测试策略

### 8.1 单元测试

```c
void test_connection_manager_basic(void) {
    ConnectionManager_t* mgr = connection_manager_create(event_loop_create());
    
    // 添加连接
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    connection_manager_add(mgr, fd, NULL, NULL);
    
    // 查找连接
    uint64_t conn_id = mgr->next_conn_id;
    Connection_t* conn = connection_manager_get(mgr, conn_id);
    
    assert(conn != NULL);
    assert(conn->fd == fd);
    assert(conn->state == CONN_STATE_CONNECTED);
    
    // 移除连接
    connection_manager_remove(mgr, conn_id);
    
    // 验证连接已移除
    conn = connection_manager_get(mgr, conn_id);
    assert(conn == NULL);
    
    connection_manager_destroy(mgr);
}
```

### 8.2 连接池测试

```c
void test_connection_pool(void) {
    ConnectionManager_t* mgr = connection_manager_create(event_loop_create());
    
    // 创建并归还10个连接
    Connection_t* conns[10];
    for (int i = 0; i < 10; ++i) {
        conns[i] = create_test_connection(i);
        connection_manager_add(mgr, conns[i]->fd, NULL, &conns[i]->remote_addr);
        
        connection_pool_return(mgr, conns[i]->conn_id);
    }
    
    // 验证连接池大小
    ConnectionManagerStats_t stats = connection_manager_get_stats(mgr);
    assert(stats.pool_size == 10);
    
    // 从连接池获取连接
    Connection_t* reused_conn = connection_pool_get(mgr, &conns[0]->remote_addr);
    assert(reused_conn != NULL);
    assert(reused_conn->conn_id == conns[0]->conn_id);
    
    // 清理
    for (int i = 0; i < 10; ++i) {
        connection_manager_remove(mgr, conns[i]->conn_id);
    }
    
    connection_manager_destroy(mgr);
}
```

## 9. 未来扩展

### 9.1 计划功能

- SSL/TLS支持：加密连接
- 连接限流：限制单个IP的连接数
- 连接过滤：黑白名单
- 连接迁移：无缝迁移连接

### 9.2 性能优化

- 零拷贝：sendfile/mmap优化
- 连接预热：预热新连接
- 批量操作：批量关闭连接
