# MessageFactory 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: MessageFactory（消息工厂）
- **模块层次**: Engine Layer（引擎层）
- **依赖模块**: 
  - ProtocolCodec（协议编解码）
  - BufferPool（缓冲池）
  - Logger（日志系统）
- **被依赖模块**: 
  - AsyncNetwork（异步网络）
  - MessageDispatcher（消息分发）
  - 所有业务模块

### 1.2 设计目标
- 提供统一的消息创建和销毁接口
- 实现高效的消息序列化和反序列化
- 支持消息注册和查找
- 实现消息类型管理
- 提供消息池优化性能

### 1.3 核心功能
- 消息创建和销毁
- 消息序列化和反序列化
- 消息类型注册和查找
- 消息池管理
- 消息验证
- 消息统计

## 2. 数据结构设计

### 2.1 MessageType（消息类型）
```c
typedef uint32_t message_type_t;

#define MSG_TYPE_INVALID       ((message_type_t)0)
#define MSG_TYPE_MIN           ((message_type_t)1)
#define MSG_TYPE_MAX           ((message_type_t)0xFFFFFF)
```

### 2.2 Message（消息对象）
```c
typedef struct Message {
    message_type_t type;           // 消息类型
    uint32_t size;                // 消息大小
    uint32_t capacity;            // 缓冲区容量
    uint8_t* data;                // 数据缓冲区
    uint32_t flags;               // 标志位
    int64_t timestamp;            // 时间戳
    uint64_t sequence_number;     // 序列号
    void* user_data;              // 用户数据
    bool is_pooled;              // 是否来自对象池
} Message;
```

### 2.3 MessageHeader（消息头）
```c
typedef struct MessageHeader {
    message_type_t type;          // 消息类型
    uint32_t size;                // 消息大小
    uint32_t flags;               // 标志位
    uint64_t sequence_number;     // 序列号
    int64_t timestamp;            // 时间戳
    uint32_t checksum;            // 校验和
} MessageHeader;
```

### 2.4 MessageHandler（消息处理器函数）
```c
typedef struct Message {
    message_type_t type;
    size_t (*serialize)(const Message* msg, void* buffer, size_t buffer_size);
    size_t (*deserialize)(const void* buffer, size_t buffer_size, Message* msg);
    bool (*validate)(const Message* msg);
    void (*cleanup)(Message* msg);
    size_t header_size;
    size_t max_body_size;
    char name[64];
    char version[16];
} MessageHandler;
```

### 2.5 MessageConfig（消息配置）
```c
typedef struct MessageConfig {
    message_type_t type;
    const char* name;
    const char* version;
    size_t header_size;
    size_t max_body_size;
    bool enable_checksum;
    bool enable_compression;
    bool enable_encryption;
    uint32_t flags;
} MessageConfig;
```

### 2.6 MessageStats（消息统计）
```c
typedef struct MessageStats {
    uint64_t total_created;
    uint64_t total_destroyed;
    uint64_t total_serialized;
    uint64_t total_deserialized;
    uint64_t total_bytes_sent;
    uint64_t total_bytes_received;
    uint64_t validate_failed;
    uint64_t serialize_failed;
    uint64_t deserialize_failed;
    double avg_message_size;
    int64_t last_create_time;
    int64_t last_destroy_time;
} MessageStats;
```

### 2.7 MessagePool（消息池）
```c
typedef struct MessagePool {
    Message** messages;           // 消息指针数组
    int capacity;                // 容量
    int count;                   // 当前数量
    int peak_count;              // 峰值数量
    mutex_t mutex;
    condition_t not_empty;
    bool is_active;
} MessagePool;
```

### 2.8 MessageFactory（消息工厂）
```c
typedef struct MessageFactory {
    MessageHandler** handlers;    // 消息处理器数组
    int handler_count;            // 处理器数量
    int handler_capacity;         // 处理器容量
    MessagePool* pool;            // 消息池
    MessageStats stats;           // 统计信息
    mutex_t mutex;
    message_type_t next_type;     // 下一个消息类型ID
    bool is_initialized;
} MessageFactory;
```

### 2.9 MessageFieldInfo（消息字段信息）
```c
typedef enum MessageFieldType {
    MESSAGE_FIELD_TYPE_INT8,
    MESSAGE_FIELD_TYPE_INT16,
    MESSAGE_FIELD_TYPE_INT32,
    MESSAGE_FIELD_TYPE_INT64,
    MESSAGE_FIELD_TYPE_UINT8,
    MESSAGE_FIELD_TYPE_UINT16,
    MESSAGE_FIELD_TYPE_UINT32,
    MESSAGE_FIELD_TYPE_UINT64,
    MESSAGE_FIELD_TYPE_FLOAT,
    MESSAGE_FIELD_TYPE_DOUBLE,
    MESSAGE_FIELD_TYPE_BOOL,
    MESSAGE_FIELD_TYPE_STRING,
    MESSAGE_FIELD_TYPE_BYTES,
    MESSAGE_FIELD_TYPE_ARRAY,
    MESSAGE_FIELD_TYPE_STRUCT
} MessageFieldType;

typedef struct MessageFieldInfo {
    MessageFieldType type;        // 字段类型
    char name[64];                // 字段名称
    size_t offset;                // 偏移量
    size_t size;                  // 大小
    bool is_optional;             // 是否可选
    bool is_array;                // 是否数组
    int array_length;             // 数组长度
    void* default_value;          // 默认值
} MessageFieldInfo;
```

## 3. 核心接口设计

### 3.1 初始化和清理
```c
// 初始化消息工厂
int message_factory_init(MessageFactory* factory, int pool_size);

// 销毁消息工厂
int message_factory_destroy(MessageFactory* factory);

// 检查是否已初始化
bool message_factory_is_initialized(MessageFactory* factory);
```

### 3.2 消息创建和销毁
```c
// 创建消息
Message* message_factory_create(MessageFactory* factory, message_type_t type);

// 创建消息（指定大小）
Message* message_factory_create_with_size(MessageFactory* factory, 
                                           message_type_t type,
                                           size_t size);

// 销毁消息
int message_factory_destroy(MessageFactory* factory, Message* message);

// 批量销毁消息
int message_factory_destroy_batch(MessageFactory* factory, 
                                    Message** messages,
                                    int count);
```

### 3.3 消息注册和查找
```c
// 注册消息类型
int message_factory_register(MessageFactory* factory,
                               message_type_t type,
                               MessageConfig* config,
                               size_t (*serialize)(const Message*, void*, size_t),
                               size_t (*deserialize)(const void*, size_t, Message*),
                               bool (*validate)(const Message*),
                               void (*cleanup)(Message*));

// 注销消息类型
int message_factory_unregister(MessageFactory* factory, message_type_t type);

// 查找消息处理器
MessageHandler* message_factory_find_handler(MessageFactory* factory, 
                                               message_type_t type);

// 检查消息类型是否已注册
bool message_factory_is_registered(MessageFactory* factory, message_type_t type);

// 获取消息名称
const char* message_factory_get_name(MessageFactory* factory, message_type_t type);

// 获取消息版本
const char* message_factory_get_version(MessageFactory* factory, message_type_t type);
```

### 3.4 消息序列化和反序列化
```c
// 序列化消息
size_t message_factory_serialize(MessageFactory* factory,
                                 const Message* message,
                                 void* buffer,
                                 size_t buffer_size);

// 反序列化消息
size_t message_factory_deserialize(MessageFactory* factory,
                                   const void* buffer,
                                   size_t buffer_size,
                                   Message* message);

// 获取序列化后大小
size_t message_factory_get_serialized_size(MessageFactory* factory,
                                          const Message* message);

// 克隆消息
Message* message_factory_clone(MessageFactory* factory, const Message* message);
```

### 3.5 消息验证
```c
// 验证消息
bool message_factory_validate(MessageFactory* factory, const Message* message);

// 验证消息头
bool message_factory_validate_header(MessageFactory* factory, const MessageHeader* header);

// 验证消息缓冲区
bool message_factory_validate_buffer(MessageFactory* factory,
                                     const void* buffer,
                                     size_t buffer_size);
```

### 3.6 消息池管理
```c
// 获取消息池大小
int message_factory_get_pool_size(MessageFactory* factory);

// 设置消息池大小
int message_factory_set_pool_size(MessageFactory* factory, int size);

// 获取空闲消息数量
int message_factory_get_free_count(MessageFactory* factory);

// 预分配消息池
int message_factory_prealloc_pool(MessageFactory* factory, int count);

// 清理消息池
int message_factory_cleanup_pool(MessageFactory* factory);
```

### 3.7 消息统计
```c
// 获取统计信息
int message_factory_get_stats(MessageFactory* factory, MessageStats* stats);

// 重置统计信息
int message_factory_reset_stats(MessageFactory* factory);

// 获取特定消息类型的统计
int message_factory_get_message_stats(MessageFactory* factory,
                                      message_type_t type,
                                      MessageStats* stats);
```

### 3.8 消息类型管理
```c`
// 分配新的消息类型
message_type_t message_factory_allocate_type(MessageFactory* factory);

// 检查消息类型是否有效
bool message_factory_is_valid_type(MessageFactory* factory, message_type_t type);

// 获取注册的消息类型数量
int message_factory_get_type_count(MessageFactory* factory);

// 获取所有消息类型
int message_factory_get_all_types(MessageFactory* factory,
                                  message_type_t* types,
                                  int max_count);
```

### 3.9 消息字段访问（高级）
```c
// 设置整型字段
int message_set_int8(Message* msg, const char* field_name, int8_t value);
int message_set_int16(Message* msg, const char* field_name, int16_t value);
int message_set_int32(Message* msg, const char* field_name, int32_t value);
int message_set_int64(Message* msg, const char* field_name, int64_t value);

// 获取整型字段
int message_get_int8(const Message* msg, const char* field_name, int8_t* value);
int message_get_int16(const Message* msg, const char* field_name, int16_t* value);
int message_get_int32(const Message* msg, const char* field_name, int32_t* value);
int message_get_int64(const Message* msg, const char* field_name, int64_t* value);

// 设置字符串字段
int message_set_string(Message* msg, const char* field_name, const char* value);

// 获取字符串字段
int message_get_string(const Message* msg, const char* field_name, char* buffer, size_t buffer_size);

// 设置字节字段
int message_set_bytes(Message* msg, const char* field_name, const void* data, size_t size);

// 获取字节字段
int message_get_bytes(const Message* msg, const char* field_name, void* buffer, size_t buffer_size);
```

## 4. 架构设计

### 4.1 消息工厂架构图
```
┌─────────────────────────────────────────────────────────┐
│                MessageFactory Module                     │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────┐        │
│  │       Message Factory                       │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Message Handlers                         │        │
│  │  • Message Pool                            │        │
│  │  • Statistics                              │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ manages                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Message Handlers                      │        │
│  ├─────────────────────────────────────────────┤        │
│  │  MSG_TYPE_LOGIN  ─▶ Handler A              │        │
│  │  MSG_TYPE_CHAT    ─▶ Handler B              │        │
│  │  MSG_TYPE_GAME    ─▶ Handler C              │        │
│  │  ...                                      │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ uses                                       │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Message Pool                         │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Pre-allocated Messages                  │        │
│  │  • Fast Allocation/Deallocation             │        │
│  │  • Reuse Optimization                      │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ produces                                    │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Message Object                        │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Type                                     │        │
│  │  • Size                                     │        │
│  │  • Data Buffer                              │        │
│  │  • Flags                                    │        │
│  │  • Timestamp                                │        │
│  │  • Sequence Number                          │        │
│  │  • User Data                                │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ serialized/deserialized by                   │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Serialization/Deserialization          │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Message Serialization                    │        │
│  │  • Message Deserialization                  │        │
│  │  • Validation                              │        │
│  │  • Checksum Calculation                    │        │
│  └─────────────────────────────────────────────┘        │
│         │                                             │
│         │ tracked by                                 │
│         ▼                                             │
│  ┌─────────────────────────────────────────────┐        │
│  │       Statistics                            │        │
│  ├─────────────────────────────────────────────┤        │
│  │  • Total Created                            │        │
│  │  • Total Destroyed                          │        │
│  │  • Total Serialized                         │        │
│  │  • Total Deserialized                       │        │
│  │  • Validation Failed                        │        │
│  │  • Avg Message Size                         │        │
│  └─────────────────────────────────────────────┘        │
│                                                         │
├─────────────────────────────────────────────────────────┤
│              Dependencies                               │
│  • ProtocolCodec (Codec Support)                        │
│  • BufferPool (Buffer Management)                       │
│  • Logger (Logging)                                     │
└─────────────────────────────────────────────────────────┘
```

### 4.2 消息创建流程图
```
Create Message
         │
         ▼
┌──────────────────────┐
│  Check Message Pool │
│  (for free messages) │
└──────────────────────┘
         │
         │ has free?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Allocate from Pool │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Initialize Message│
│  • Set type         │
│  • Set size         │
│  • Set timestamp    │
│  • Set sequence     │
└──────────────────────┘
         │
         │ no free?
         ▼
      ┌──┴──┐
      │ No  │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Allocate New       │
│  Message            │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Initialize Message│
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Statistics  │
└──────────────────────┘
         │
         ▼
    Success
```

### 4.3 消息序列化流程图
```
Serialize Message
         │
         ▼
┌──────────────────────┐
│  Validate Message   │
└──────────────────────┘
         │
         │ valid?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Find Handler      │
│  (by message type)  │
└──────────────────────┘
         │
         │ found?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Call Serialize     │
│  Handler            │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Write Message      │
│  Header              │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Write Message      │
│  Body                │
└──────────────────────┘
         │
         │ checksum enabled?
         ▼
      ┌──┴──┐
      │ Yes │
      └──┬──┘
         │
         ▼
┌──────────────────────┐
│  Calculate Checksum │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Write Checksum     │
└──────────────────────┘
         │
         ▼
┌──────────────────────┐
│  Update Statistics  │
└──────────────────────┘
         │
         ▼
    Success
```

## 5. 实现细节

### 5.1 消息ID分配
- 使用原子递增器分配消息ID
- 消息ID范围: 1 ~ MSG_TYPE_MAX
- 消息ID 0 保留为无效ID

### 5.2 消息池管理
- 使用ObjectPool管理Message对象
- 预分配消息池
- 重用消息对象减少分配开销
- 支持动态扩容

### 5.3 序列化实现
- 消息头序列化: 固定格式
- 消息体序列化: 根据处理器实现
- 支持大端序和小端序
- 支持网络字节序

### 5.4 反序列化实现
- 消息头反序列化: 固定格式
- 消息体反序列化: 根据处理器实现
- 消息验证: 校验和、长度检查
- 错误处理: 部分完成情况

### 5.5 校验和计算
- 使用CRC32算法
- 可选功能
- 仅在配置启用时计算

### 5.6 消息验证
- 类型验证: 检查消息类型是否已注册
- 大小验证: 检查消息大小是否合理
- 内容验证: 可选的自定义验证
- 校验和验证: 可选的校验和检查

### 5.7 内存管理
- Message对象使用ObjectPool管理
- 数据缓冲区使用BufferPool管理
- 处理器数组动态扩容
- 避免内存碎片

## 6. 使用示例

### 6.1 初始化消息工厂
```c
// 初始化消息工厂
MessageFactory factory;
int result = message_factory_init(&factory, 1000); // 池大小1000
if (result != 0) {
    // 初始化失败
}
```

### 6.2 注册消息类型
```c
// 消息序列化函数
size_t serialize_login(const Message* msg, void* buffer, size_t buffer_size) {
    // 序列化登录消息
    // ...
    return serialized_size;
}

// 消息反序列化函数
size_t deserialize_login(const void* buffer, size_t buffer_size, Message* msg) {
    // 反序列化登录消息
    // ...
    return deserialized_size;
}

// 消息验证函数
bool validate_login(const Message* msg) {
    // 验证登录消息
    // ...
    return true;
}

// 消息清理函数
void cleanup_login(Message* msg) {
    // 清理登录消息
    // ...
}

// 创建配置
MessageConfig config;
config.type = 1001;
config.name = "LOGIN";
config.version = "1.0";
config.header_size = sizeof(MessageHeader);
config.max_body_size = 4096;
config.enable_checksum = true;
config.enable_compression = false;
config.enable_encryption = false;

// 注册消息
result = message_factory_register(&factory,
                                   1001, // type
                                   &config,
                                   serialize_login,
                                   deserialize_login,
                                   validate_login,
                                   cleanup_login);
if (result != 0) {
    // 注册失败
}
```

### 6.3 创建和销毁消息
```c
// 创建消息
Message* msg = message_factory_create(&factory, 1001);
if (!msg) {
    // 创建失败
}

// 使用消息
// ...

// 销毁消息
message_factory_destroy(&factory, msg);
```

### 6.4 序列化和反序列化
```c
// 序列化消息
uint8_t buffer[4096];
size_t serialized_size = message_factory_serialize(&factory, msg, buffer, sizeof(buffer));
if (serialized_size == 0) {
    // 序列化失败
}

// 反序列化消息
Message* new_msg = message_factory_create(&factory, 0);
size_t deserialized_size = message_factory_deserialize(&factory, buffer, serialized_size, new_msg);
if (deserialized_size == 0) {
    // 反序列化失败
}
```

### 6.5 使用消息字段
```c
// 设置字段
message_set_int32(msg, "user_id", 12345);
message_set_string(msg, "username", "player1");
message_set_string(msg, "password", "password123");

// 获取字段
int32_t user_id;
message_get_int32(msg, "user_id", &user_id);

char username[64];
message_get_string(msg, "username", username, sizeof(username));
```

### 6.6 获取统计信息
```c
// 获取统计信息
MessageStats stats;
message_factory_get_stats(&factory, &stats);

printf("Total Created: %lu\n", stats.total_created);
printf("Total Destroyed: %lu\n", stats.total_destroyed);
printf("Total Serialized: %lu\n", stats.total_serialized);
printf("Avg Message Size: %.2f\n", stats.avg_message_size);
```

## 7. 性能优化

### 7.1 对象池优化
- 预分配消息池
- 重用消息对象
- 减少内存分配开销

### 7.2 序列化优化
- 零拷贝序列化
- 批量序列化
- 内存对齐优化

### 7.3 反序列化优化
- 直接反序列化到消息对象
- 避免中间缓冲区
- 批量反序列化

### 7.4 内存优化
- 使用BufferPool管理缓冲区
- 预分配固定大小缓冲区
- 重用缓冲区

### 7.5 查找优化
- 使用HashMap快速查找处理器
- 缓存常用消息处理器
- 减少锁竞争

## 8. 线程安全

### 8.1 线程安全保证
- 消息池使用mutex保护
- 处理器数组使用mutex保护
- 统计信息使用原子操作

### 8.2 锁策略
- 短临界区: 快速完成操作
- 细粒度锁: 消息池和统计独立锁
- 避免死锁: 所有锁获取顺序一致

### 8.3 线程安全接口
- `message_factory_create()` - 线程安全
- `message_factory_destroy()` - 线程安全
- `message_factory_serialize()` - 线程安全
- `message_factory_deserialize()` - 线程安全

## 9. 测试策略

### 9.1 单元测试
- 初始化和清理
- 消息创建和销毁
- 注册和查找
- 序列化和反序列化
- 消息验证

### 9.2 集成测试
- 与ProtocolCodec集成
- 与BufferPool集成
- 多线程并发

### 9.3 性能测试
- 创建/销毁性能
- 序列化/反序列化性能
- 内存使用

### 9.4 压力测试
- 大量消息创建
- 大量消息序列化
- 长时间运行稳定性

## 10. 消息扩展

### 10.1 高级特性
- 消息压缩
- 消息加密
- 消息签名

### 10.2 消息版本管理
- 版本兼容
- 版本迁移
- 向后兼容

### 10.3 消息协议
- 自定义协议
- 协议扩展
- 协议适配

### 10.4 消息监控
- 消息追踪
- 消息分析
- 消息统计

### 10.5 未来特性
- 消息路由
- 消息转换
- 消息聚合
