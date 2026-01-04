# IOUring 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: IOUring（Linux io_uring高性能I/O）
- **模块层次**: Engine Layer（引擎层）
- **依赖模块**: 
  - EventLoop（事件循环）
  - Socket（Socket封装）
  - Logger（日志系统）
- **被依赖模块**: 
  - AsyncNetwork（异步网络）
  - ConnectionManager（连接管理）

### 1.2 设计目标
- 提供Linux io_uring的高性能封装
- 实现零拷贝I/O操作
- 支持异步I/O和多路复用
- 与EventLoop无缝集成
- 提供向后兼容的同步I/O接口

### 1.3 核心功能
- io_uring初始化和配置
- 提交I/O操作
- 完成队列处理
- 缓冲区管理
- 批量操作支持
- 性能监控

## 2. 数据结构设计

### 2.1 IOUringConfig（配置）
```c
typedef struct IOUringConfig {
    int entries;                // 队列深度
    int flags;                  // io_uring标志
    int sq_thread_cpu;          // SQ线程CPU绑定
    int sq_thread_idle;         // SQ线程空闲时间
    int cq_thread_cpu;          // CQ线程CPU绑定
    bool use_fixed_buffers;     // 使用固定缓冲区
    bool use_registered_files;  // 使用注册文件
    int max_registered_files;   // 最大注册文件数
    int max_registered_buffers; // 最大注册缓冲区数
} IOUringConfig;
```

### 2.2 IOUringOpType（操作类型）
```c
typedef enum IOUringOpType {
    IOURING_OP_READV,           // 读操作
    IOURING_OP_WRITEV,          // 写操作
    IOURING_OP_FSYNC,           // 同步
    IOURING_OP_READ_FIXED,      // 固定缓冲区读
    IOURING_OP_WRITE_FIXED,     // 固定缓冲区写
    IOURING_OP_POLL_ADD,        // 添加轮询
    IOURING_OP_POLL_REMOVE,     // 移除轮询
    IOURING_OP_ACCEPT,          // 接受连接
    IOURING_OP_CONNECT,         // 连接
    IOURING_OP_RECV,            // 接收
    IOURING_OP_SEND,            // 发送
    IOURING_OP_TIMEOUT,         // 超时
    IOURING_OP_ASYNC_CANCEL     // 取消异步操作
} IOUringOpType;
```

### 2.3 IOUringRequest（请求）
```c
typedef struct IOUringRequest {
    IOUringOpType op_type;
    int fd;
    union {
        struct iovec* iov;
        void* buffer;
        struct sockaddr* addr;
        struct __kernel_timespec* timeout;
    } data;
    unsigned int iov_count;
    size_t nbytes;
    int flags;
    void* user_data;
    uint64_t sequence_number;
} IOUringRequest;
```

### 2.4 IOUringCompletion（完成）
```c
typedef struct IOUringCompletion {
    int res;                    // 返回值
    uint64_t user_data;         // 用户数据
    unsigned flags;            // 标志
    int64_t completion_time;    // 完成时间
} IOUringCompletion;
```

### 2.5 IOUringBuffer（缓冲区）
```c
typedef struct IOUringBuffer {
    void* data;                 // 数据指针
    size_t size;                // 大小
    int buffer_id;             // 缓冲区ID
    bool is_registered;        // 是否已注册
    bool is_in_use;            // 是否在使用中
} IOUringBuffer;
```

### 2.6 IOUringFile（文件）
```c
typedef struct IOUringFile {
    int fd;                    // 文件描述符
    int file_index;            // 文件索引
    bool is_registered;        // 是否已注册
    int64_t last_used_time;    // 最后使用时间
} IOUringFile;
```

### 2.7 IOUringStats（统计）
```c
typedef struct IOUringStats {
    uint64_t total_submissions;
    uint64_t total_completions;
    uint64_t failed_submissions;
    uint64_t failed_completions;
    uint64_t bytes_read;
    uint64_t bytes_written;
    double avg_latency_ms;
    uint64_t submissions_in_flight;
    uint64_t completions_pending;
} IOUringStats;
```

### 2.8 IOUring（io_uring实例）
```c
typedef struct IOUring {
    struct io_uring ring;
    IOUringConfig config;
    IOUringBuffer* registered_buffers;
    int registered_buffer_count;
    IOUringFile* registered_files;
    int registered_file_count;
    mutex_t sq_mutex;
    mutex_t cq_mutex;
    IOUringStats stats;
    bool is_initialized;
    bool use_zero_copy;
} IOUring;
```

### 2.9 IOUringCallback（回调）
```c
typedef void (*iou_completion_callback_t)(IOUringCompletion* completion, void* user_data);
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 初始化io_uring
int iou_init(IOUring* iou, IOUringConfig* config);

// 销毁io_uring
int iou_destroy(IOUring* iou);

// 检查是否可用（仅在Linux上可用）
bool iou_is_available();

// 获取io_uring版本
int iou_get_version();
```

### 3.2 提交操作
```c
// 提交读操作
int iou_submit_read(IOUring* iou, int fd, void* buffer, size_t size, 
                     uint64_t user_data, iou_completion_callback_t callback);

// 提交写操作
int iou_submit_write(IOUring* iou, int fd, const void* buffer, size_t size,
                      uint64_t user_data, iou_completion_callback_t callback);

// 提交读v操作
int iou_submit_readv(IOUring* iou, int fd, struct iovec* iov, unsigned iov_count,
                      uint64_t user_data, iou_completion_callback_t callback);

// 提交写v操作
int iou_submit_writev(IOUring* iou, int fd, struct iovec* iov, unsigned iov_count,
                       uint64_t user_data, iou_completion_callback_t callback);

// 提交接受连接操作
int iou_submit_accept(IOUring* iou, int listen_fd, struct sockaddr* addr,
                       socklen_t* addrlen, uint64_t user_data,
                       iou_completion_callback_t callback);

// 提交连接操作
int iou_submit_connect(IOUring* iou, int fd, const struct sockaddr* addr,
                        socklen_t addrlen, uint64_t user_data,
                        iou_completion_callback_t callback);

// 提交轮询操作
int iou_submit_poll_add(IOUring* iou, int fd, short poll_mask,
                         uint64_t user_data, iou_completion_callback_t callback);

// 提交取消操作
int iou_submit_cancel(IOUring* iou, uint64_t user_data_to_cancel,
                       uint64_t user_data, iou_completion_callback_t callback);
```

### 3.3 批量操作
```c
// 批量提交操作
int iou_submit_batch(IOUring* iou, IOUringRequest* requests, int count);

// 批量获取完成
int iou_get_completions(IOUring* iou, IOUringCompletion* completions, int max_count);

// 刷新提交队列
int iou_submit_flush(IOUring* iou);

// 刷新完成队列
int iou_get_completion_flush(IOUring* iou);
```

### 3.4 缓冲区管理
```c
// 注册固定缓冲区
int iou_register_buffers(IOUring* iou, IOUringBuffer* buffers, int count);

// 注销固定缓冲区
int iou_unregister_buffers(IOUring* iou);

// 获取固定缓冲区
IOUringBuffer* iou_get_buffer(IOUring* iou, int buffer_id);

// 释放固定缓冲区
int iou_release_buffer(IOUring* iou, int buffer_id);
```

### 3.5 文件管理
```c
// 注册文件
int iou_register_files(IOUring* iou, int* fds, int count);

// 更新注册文件
int iou_update_files(IOUring* iou, int* fds, int offset, int count);

// 注销文件
int iou_unregister_files(IOUring* iou);

// 获取注册文件
IOUringFile* iou_get_file(IOUring* iou, int fd);
```

### 3.6 超时操作
```c
// 提交超时操作
int iou_submit_timeout(IOUring* iou, struct __kernel_timespec* ts,
                        unsigned count, uint64_t user_data,
                        iou_completion_callback_t callback);

// 取消超时操作
int iou_cancel_timeout(IOUring* iou, uint64_t timeout_user_data);
```

### 3.7 统计和监控
```c
// 获取统计信息
int iou_get_stats(IOUring* iou, IOUringStats* stats);

// 重置统计信息
int iou_reset_stats(IOUring* iou);

// 获取队列深度
int iou_get_queue_depth(IOUring* iou);

// 获取待处理操作数
int iou_get_pending_operations(IOUring* iou);
```

### 3.8 集成EventLoop
```c
// 创建io_uring事件循环
event_loop_t* iou_create_event_loop(IOUring* iou);

// 添加io_uring到事件循环
int iou_add_to_event_loop(event_loop_t* loop, IOUring* iou);

// 从事件循环移除io_uring
int iou_remove_from_event_loop(event_loop_t* loop, IOUring* iou);
```

## 4. 架构设计

### 4.1 IOUring架构图
```
┌─────────────────────────────────────────────────────────┐
│                  IOUring Module                           │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │         IOUring Instance                    │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • struct io_uring ring                     │        │
│  │  • Configuration                           │        │
│  │  • Registered Buffers                      │        │
│  │  • Registered Files                        │        │
│  │  • Statistics                              │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ contains                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Submission Queue (SQ)                 │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Array of SQEs                           │        │
│  │  • Head/Tail Indexes                       │        │
│  │  • Mutex Protection                        │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ submits to                                  │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Kernel io_uring                      │        │
│  │  (Kernel-Space Processing)                 │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ completions from                            │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Completion Queue (CQ)                 │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Array of CQEs                           │        │
│  │  • Head/Tail Indexes                       │        │
│  │  • Mutex Protection                        │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ processed by                                │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Completion Handler Thread            │        │
│  │  (or EventLoop Integration)                │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ invokes                                     │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Completion Callbacks                  │        │
│  │  • User Callbacks                          │        │
│  │  • Statistics Update                       │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Registered Resources                  │        │
│  ├─────────────────────────────────────────────┤        │
│  │  Fixed Buffers:                             │        │
│  │  • Buffer 0, Buffer 1, ...                  │        │
│  │  • Zero-Copy Read/Write                    │        │
│  │                                             │        │
│  │  Registered Files:                         │        │
│  │  • File 0, File 1, ...                     │        │
│  │  • Fast File Access                        │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • EventLoop (Event Loop Integration)                   │
│  • Socket (Socket Operations)                           │
│  • Logger (Logging)                                     │
│  • Linux Kernel 5.1+ (io_uring support)                │
└─────────────────────────────────────────────────────────┘
```

### 4.2 I/O操作流程图
```
Submit I/O Operation
         │
         ▼
┌──────────────────────┐
│  Create IOUring      │
│  Request             │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Allocate SQE       │
│  (from SQ)          │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Fill SQE           │
│  • Set op type      │
│  • Set fd           │
│  • Set buffers      │
│  • Set user_data    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Submit to Kernel   │
│  (io_uring_enter)    │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Statistics  │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Kernel Processes   │
│  I/O Operation      │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Completion Ready   │
│  (CQ updated)       │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Get Completion     │
│  (from CQ)          │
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
IOUring + EventLoop Integration
         │
         ▼
┌──────────────────────┐
│  Initialize io_uring│
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Create io_uring     │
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
│  Check io_uring CQ   │
│  (for completions)   │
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
│  Process All CQEs   │
│  (batch processing)  │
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

### 5.1 io_uring初始化
- 使用`io_uring_queue_init()`初始化
- 根据配置设置队列深度和标志
- 支持CPU绑定和线程亲和性

### 5.2 提交操作
- 使用`io_uring_get_sqe()`获取SQE
- 填充SQE内容（操作类型、文件描述符、缓冲区等）
- 使用`io_uring_submit()`提交到内核
- 支持批量提交以提高性能

### 5.3 完成处理
- 使用`io_uring_wait_cqe()`等待完成
- 使用`io_uring_peek_cqe()`非阻塞检查完成
- 支持批量获取完成（`io_uring_wait_cqe_nr()`）
- 处理完成后调用用户回调

### 5.4 固定缓冲区
- 使用`io_uring_register_buffers()`注册缓冲区
- 零拷贝读写操作
- 缓冲区ID用于快速访问
- 需要预先分配和管理缓冲区

### 5.5 注册文件
- 使用`io_uring_register_files()`注册文件
- 避免每次操作时查找文件
- 支持动态更新注册文件
- 提高文件I/O性能

### 5.6 超时机制
- 使用`io_uring_timeout()`操作
- 支持绝对时间和相对时间
- 可以取消超时操作
- 用于实现定时器功能

### 5.7 零拷贝优化
- 使用固定缓冲区实现零拷贝
- 减少内存复制
- 提高I/O吞吐量
- 降低CPU使用率

### 5.8 内存管理
- 使用ArenaAllocator分配IOUringRequest
- 固定缓冲区使用预分配内存
- 注册文件使用数组管理
- 避免内存碎片

## 6. 使用示例

### 6.1 初始化io_uring
```c
// 创建配置
IOUringConfig config;
config.entries = 1024;
config.flags = 0;
config.sq_thread_cpu = -1;
config.sq_thread_idle = 0;
config.use_fixed_buffers = true;
config.max_registered_buffers = 256;
config.max_registered_files = 256;

// 初始化io_uring
IOUring iou;
int result = iou_init(&iou, &config);
if (result != 0) {
    // 初始化失败
}
```

### 6.2 异步读操作
```c
// 完成回调
void on_read_complete(IOUringCompletion* completion, void* user_data) {
    if (completion->res < 0) {
        printf("Read failed: %d\n", completion->res);
    } else {
        printf("Read %d bytes\n", completion->res);
    }
}

// 提交读操作
char buffer[4096];
uint64_t user_data = 0x1234;
int result = iou_submit_read(&iou, fd, buffer, sizeof(buffer), 
                              user_data, on_read_complete);
if (result != 0) {
    // 提交失败
}
```

### 6.3 使用固定缓冲区
```c
// 注册固定缓冲区
IOUringBuffer buffers[256];
for (int i = 0; i < 256; i++) {
    buffers[i].data = malloc(4096);
    buffers[i].size = 4096;
    buffers[i].buffer_id = i;
    buffers[i].is_registered = false;
}

int result = iou_register_buffers(&iou, buffers, 256);
if (result != 0) {
    // 注册失败
}

// 使用固定缓冲区读操作
int result = iou_submit_read_fixed(&iou, fd, buffer_id, 4096,
                                     user_data, on_read_complete);
```

### 6.4 异步接受连接
```c
// 完成回调
void on_accept_complete(IOUringCompletion* completion, void* user_data) {
    if (completion->res >= 0) {
        printf("Accepted connection, fd: %d\n", completion->res);
        // 处理新连接
    }
}

// 提交接受操作
struct sockaddr_in client_addr;
socklen_t client_len = sizeof(client_addr);
uint64_t user_data = 0x5678;
int result = iou_submit_accept(&iou, listen_fd, 
                                  (struct sockaddr*)&client_addr, &client_len,
                                  user_data, on_accept_complete);
```

### 6.5 EventLoop集成
```c
// 创建io_uring事件循环
IOUring iou;
iou_init(&iou, &config);

// 创建事件循环
event_loop_t* loop = event_loop_create();

// 添加io_uring到事件循环
iou_add_to_event_loop(loop, &iou);

// 运行事件循环
event_loop_run(loop);

// 清理
iou_remove_from_event_loop(loop, &iou);
event_loop_destroy(loop);
iou_destroy(&iou);
```

## 7. 性能优化

### 7.1 批量操作
- 批量提交I/O操作
- 批量获取完成
- 减少系统调用次数

### 7.2 零拷贝
- 使用固定缓冲区
- 避免内存复制
- 提高吞吐量

### 7.3 注册优化
- 注册文件描述符
- 注册固定缓冲区
- 减少查找开销

### 7.4 队列深度调整
- 根据负载调整队列深度
- 避免队列满或空
- 平衡延迟和吞吐量

### 7.5 CPU绑定
- 绑定SQ线程到特定CPU
- 绑定CQ线程到特定CPU
- 提高缓存命中率

## 8. 线程安全

### 8.1 线程安全保证
- SQ和CQ使用mutex保护
- 注册资源使用mutex保护
- 统计信息使用原子操作

### 8.2 锁策略
- 短临界区: 快速完成提交
- 细粒度锁: SQ和CQ独立锁
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `iou_submit_read()` - 线程安全
- `iou_submit_write()` - 线程安全
- `iou_get_completions()` - 线程安全
- `iou_register_buffers()` - 线程安全

## 9. 测试策略

### 9.1 单元测试
- 初始化和清理
- 提交各种I/O操作
- 完成处理
- 缓冲区管理
- 文件管理

### 9.2 集成测试
- EventLoop集成
- Socket操作
- 多线程并发

### 9.3 性能测试
- 吞吐量测试
- 延迟测试
- 与epoll对比

### 9.4 压力测试
- 高I/O负载
- 大量并发连接
- 长时间运行稳定性

## 10. IOUring扩展

### 10.1 高级功能
- 支持io_uring高级特性
- 多线程SQ/CQ
- 接收多路复用

### 10.2 性能优化
- 硬件加速
- NUMA优化
- 批处理优化

### 10.3 监控和调试
- 性能监控
- 调试工具
- 性能分析

### 10.4 跨平台兼容
- 提供回退到epoll
- 统一接口
- 自动检测可用性

### 10.5 未来特性
- 支持新版io_uring特性
- GPU直接访问
- 网络加速
