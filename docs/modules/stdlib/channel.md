# Channel 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Channel（协程通道）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - CoroutineScheduler（协程调度器）
  - Mutex（互斥锁）
  - Condition（条件变量）

### 1.2 设计目标
- 提供协程间通信机制
- 支持有缓冲和无缓冲通道
- 支持发送和接收
- 实现阻塞式和超时操作
- 线程安全

### 1.3 核心功能
- 创建和销毁通道
- 发送数据
- 接收数据
- 关闭通道
- 选择操作

## 2. 数据结构设计

```c
typedef struct Channel {
    void* buffer;
    size_t capacity;
    size_t size;
    size_t element_size;
    mutex_t mutex;
    condition_t send_cond;
    condition_t recv_cond;
    bool is_closed;
    char name[64];
    int64_t total_sends;
    int64_t total_receives;
} Channel;

typedef struct ChannelStats {
    size_t capacity;
    size_t size;
    bool is_closed;
    int64_t total_sends;
    int64_t total_receives;
    int64_t send_count;
    int64_t receive_count;
} ChannelStats;
```

## 3. 核心接口设计

```c
int channel_create(Channel* ch, size_t capacity, size_t element_size, const char* name);
int channel_destroy(Channel* ch);
int channel_send(Channel* ch, void* data);
int channel_recv(Channel* ch, void* data);
int channel_send_timeout(Channel* ch, void* data, int64_t timeout_ms);
int channel_recv_timeout(Channel* ch, void* data, int64_t timeout_ms);
int channel_try_send(Channel* ch, void* data);
int channel_try_recv(Channel* ch, void* data);
int channel_close(Channel* ch);
bool channel_is_closed(Channel* ch);
int channel_get_stats(Channel* ch, ChannelStats* stats);
```

## 4. 使用示例

```c
Channel ch;
channel_create(&ch, 10, sizeof(int), "int_channel");

// 发送
int value = 42;
channel_send(&ch, &value);

// 接收
int received;
channel_recv(&ch, &received);

// 关闭
channel_close(&ch);
channel_destroy(&ch);
```

## 5. 实现细节
- 有缓冲通道：使用环形缓冲区
- 无缓冲通道：直接同步
- 条件变量阻塞
