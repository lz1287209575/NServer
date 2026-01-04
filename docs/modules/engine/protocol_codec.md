# ProtocolCodec 模块设计文档

## 1. 模块概述

**模块名称**：ProtocolCodec  
**所属层级**：Engine Layer  
**文件路径**：`src/engine/include/protocol_codec.h`, `src/engine/src/protocol_codec.c`  
**职责**：提供协议编解码框架，支持多种协议格式

### 1.1 设计目标

- 可扩展：支持自定义协议编解码
- 高性能：零拷贝编解码
- 类型安全：强类型的协议定义
- 协议测试：独立测试协议（符合宪法IV）
- 协议版本化：支持协议版本管理

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 协议注册 | 注册自定义协议编解码器 |
| 编码 | 将消息对象编码为字节流 |
| 解码 | 将字节流解码为消息对象 |
| 协议版本 | 支持多版本协议 |
| 协议测试 | 协议测试接口 |
| 消息工厂 | 创建/销毁消息对象 |

## 2. 数据结构设计

### 2.1 协议头

```c
typedef struct ProtocolHeader {
    uint32_t protocol_id;      // 协议ID
    uint32_t length;          // 消息体长度
    uint32_t version;          // 协议版本
    uint32_t seq;             // 序列号（可选）
    uint32_t checksum;        // 校验和（可选）
    uint32_t flags;           // 标志位
} ProtocolHeader_t;
```

### 2.2 消息对象

```c
typedef struct Message {
    uint32_t protocol_id;      // 协议ID
    uint32_t version;          // 协议版本
    uint32_t seq;             // 序列号
    void* body;               // 消息体
    size_t body_size;         // 消息体大小
    uint64_t conn_id;         // 连接ID
    void* user_data;          // 用户数据
} Message_t;
```

### 2.3 协议编解码器

```c
typedef int (*EncodeFunc)(const Message_t* msg, ByteBuffer_t* buffer);
typedef int (*DecodeFunc)(const ByteBuffer_t* buffer, Message_t* msg);

typedef struct ProtocolCodec {
    uint32_t protocol_id;      // 协议ID
    uint32_t version;          // 协议版本
    const char* name;         // 协议名称
    size_t header_size;        // 协议头大小
    
    EncodeFunc encode;         // 编码函数
    DecodeFunc decode;         // 解码函数
    
    void* user_data;          // 用户数据
} ProtocolCodec_t;
```

### 2.4 协议管理器

```c
typedef struct ProtocolManager {
    HashMap_t* codecs;       // 协议哈希表（protocol_id -> ProtocolCodec_t*）
    
    uint32_t next_id;          // 下一个协议ID
    
    // 默认编解码器
    ProtocolCodec_t* default_codec;
    
    volatile bool running;
    Mutex_t mutex;
} ProtocolManager_t;
```

### 2.5 协议测试接口

```c
typedef struct ProtocolTestInterface {
    ProtocolManager_t* manager;
    
    // 测试工具
    Message_t* (*create_test_message)(uint32_t protocol_id);
    int (*encode_test_message)(const Message_t* msg, ByteBuffer_t* buffer);
    int (*decode_test_message)(const ByteBuffer_t* buffer, Message_t* msg);
    
    void* user_data;
} ProtocolTestInterface_t;
```

## 3. 核心接口设计

### 3.1 协议管理器

```c
// 创建协议管理器
ProtocolManager_t* protocol_manager_create(void);

// 销毁协议管理器
void protocol_manager_destroy(ProtocolManager_t* manager);

// 注册协议
int protocol_manager_register(ProtocolManager_t* manager,
                              uint32_t protocol_id,
                              const char* name,
                              EncodeFunc encode,
                              DecodeFunc decode,
                              size_t header_size,
                              uint32_t version);

// 注销协议
int protocol_manager_unregister(ProtocolManager_t* manager, uint32_t protocol_id);

// 获取协议编解码器
ProtocolCodec_t* protocol_manager_get_codec(ProtocolManager_t* manager,
                                       uint32_t protocol_id);

// 编码消息
int protocol_manager_encode(ProtocolManager_t* manager,
                           const Message_t* msg,
                           ByteBuffer_t* buffer);

// 解码消息
int protocol_manager_decode(ProtocolManager_t* manager,
                           const ByteBuffer_t* buffer,
                           Message_t* msg);
```

### 3.2 消息操作

```c
// 创建消息
Message_t* message_create(uint32_t protocol_id, void* body, size_t body_size);

// 创建消息（带连接ID）
Message_t* message_create_with_conn(uint32_t protocol_id,
                                   void* body, size_t body_size,
                                   uint64_t conn_id);

// 销毁消息
void message_destroy(Message_t* msg);

// 设置消息头
int message_set_header(Message_t* msg, const ProtocolHeader_t* header);

// 获取消息头
int message_get_header(const Message_t* msg, ProtocolHeader_t* header);
```

### 3.3 协议测试接口

```c
// 创建测试接口
ProtocolTestInterface_t* protocol_test_interface_create(ProtocolManager_t* manager);

// 销毁测试接口
void protocol_test_interface_destroy(ProtocolTestInterface_t* interface);

// 创建测试消息
Message_t* protocol_create_test_message(uint32_t protocol_id);

// 编码测试消息
int protocol_encode_test_message(const Message_t* msg, ByteBuffer_t* buffer);

// 解码测试消息
int protocol_decode_test_message(const ByteBuffer_t* buffer, Message_t* msg);
```

### 3.4 编解码器宏

```c
// 定义协议编解码器
#define REGISTER_PROTOCOL(mgr, id, name, ver, encode_func, decode_func) \
    protocol_manager_register(mgr, id, name, encode_func, decode_func, \
                             sizeof(ProtocolHeader_t), ver)

// 简单编解码器宏（用于定长消息）
#define SIMPLE_CODEC(name, struct_type, field_type) \
    int encode_##name(const Message_t* msg, ByteBuffer_t* buffer) { \
        const struct_type* body = (const struct_type*)msg->body; \
        buffer_write_##field_type(buffer, body->field); \
        return 0; \
    } \
    int decode_##name(const ByteBuffer_t* buffer, Message_t* msg) { \
        struct_type* body = malloc(sizeof(struct_type)); \
        buffer_read_##field_type(buffer, &body->field); \
        msg->body = body; \
        msg->body_size = sizeof(struct_type); \
        return 0; \
    }
```

## 4. 架构设计

### 4.1 ProtocolCodec模块架构

```
┌─────────────────────────────────────────┐
│         ProtocolCodec Module        │
├─────────────────────────────────────────┤
│  Protocol Manager                       │
│  - register/unregister                   │
│  - get codec                             │
│  - encode/decode                        │
├─────────────────────────────────────────┤
│  Message Factory                        │
│  - create/destroy                        │
│  - header management                   │
├─────────────────────────────────────────┤
│  Protocol Test Interface                │
│  - create test message                  │
│  - encode/decode for testing           │
├─────────────────────────────────────────┤
│  Built-in Codecs                        │
│  - simple codec                        │
│  - json codec                          │
│  - binary codec                        │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
ByteBuffer   HashMap
    │                │
    └────────────────┘
```

### 4.2 编码流程

```
Application
       │
       │ create message
       │
       ↓
Message Object
       │
       │ encode()
       │
       ↓
ProtocolCodec
       │
       │ write header
       │ ──> protocol_id, length, version
       │
       │ encode body
       │ ──> serialize to buffer
       │
       ↓
ByteBuffer
       │
       │ data()
       │
       ↓
Network Send
```

### 4.3 解码流程

```
Network Receive
       │
       │ recv()
       │
       ↓
ByteBuffer
       │
       │ read header
       │ ──> protocol_id, length, version
       │
       │ get codec()
       │
       ↓
ProtocolCodec
       │
       │ decode body
       │ ──> deserialize from buffer
       │
       ↓
Message Object
       │
       │ process()
       │
       ↓
Application
```

## 5. 实现细节

### 5.1 协议头编码

```c
int protocol_encode_header(const ProtocolHeader_t* header, ByteBuffer_t* buffer) {
    // 编码协议头
    buffer_write_uint32(buffer, header->protocol_id);
    buffer_write_uint32(buffer, header->length);
    buffer_write_uint32(buffer, header->version);
    buffer_write_uint32(buffer, header->seq);
    buffer_write_uint32(buffer, header->checksum);
    buffer_write_uint32(buffer, header->flags);
    
    return 0;
}

int protocol_decode_header(const ByteBuffer_t* buffer, ProtocolHeader_t* header) {
    // 解码协议头
    header->protocol_id = buffer_read_uint32(buffer);
    header->length = buffer_read_uint32(buffer);
    header->version = buffer_read_uint32(buffer);
    header->seq = buffer_read_uint32(buffer);
    header->checksum = buffer_read_uint32(buffer);
    header->flags = buffer_read_uint32(buffer);
    
    return 0;
}
```

### 5.2 消息编码

```c
int protocol_manager_encode(ProtocolManager_t* mgr,
                           const Message_t* msg,
                           ByteBuffer_t* buffer) {
    // 获取协议编解码器
    ProtocolCodec_t* codec = protocol_manager_get_codec(mgr, msg->protocol_id);
    if (!codec) {
        return -1;
    }
    
    // 编码协议头
    ProtocolHeader_t header;
    header.protocol_id = msg->protocol_id;
    header.length = msg->body_size;
    header.version = msg->version;
    header.seq = msg->seq;
    header.checksum = calculate_checksum(msg->body, msg->body_size);
    header.flags = 0;
    
    protocol_encode_header(&header, buffer);
    
    // 调用编解码器编码消息体
    return codec->encode(msg, buffer);
}
```

### 5.3 消息解码

```c
int protocol_manager_decode(ProtocolManager_t* manager,
                           const ByteBuffer_t* buffer,
                           Message_t* msg) {
    // 解码协议头
    ProtocolHeader_t header;
    protocol_decode_header(buffer, &header);
    
    // 设置消息属性
    msg->protocol_id = header.protocol_id;
    msg->version = header.version;
    msg->seq = header.seq;
    msg->body_size = header.length;
    
    // 获取协议编解码器
    ProtocolCodec_t* codec = protocol_manager_get_codec(manager, msg->protocol_id);
    if (!codec) {
        return -1;
    }
    
    // 调用编解码器解码消息体
    return codec->decode(buffer, msg);
}
```

### 5.4 校验和计算

```c
uint32_t calculate_checksum(const void* data, size_t size) {
    uint32_t checksum = 0;
    const uint8_t* bytes = (const uint8_t*)data;
    
    for (size_t i = 0; i < size; ++i) {
        checksum = (checksum << 8) ^ bytes[i];
        checksum = (checksum >> 16) ^ (checksum & 0xFFFF);
        checksum = (checksum << 8) ^ bytes[i];
        checksum = (checksum >> 16) ^ (checksum & 0xFFFF);
    }
    
    return checksum;
}
```

## 6. 使用示例

### 6.1 定义协议

```c
// 登录协议
typedef struct LoginRequest {
    uint32_t protocol_id;      // 协议ID
    uint32_t version;          // 版本
    char username[32];       // 用户名
    char password[64];       // 密码
} LoginRequest_t;

// 编码函数
int encode_login_request(const Message_t* msg, ByteBuffer_t* buffer) {
    const LoginRequest_t* req = (const LoginRequest_t*)msg->body;
    
    // 编码用户名和密码
    buffer_write_string(buffer, req->username);
    buffer_write_string(buffer, req->password);
    
    return 0;
}

// 解码函数
int decode_login_request(const ByteBuffer_t* buffer, Message_t* msg) {
    LoginRequest_t* req = malloc(sizeof(LoginRequest_t));
    if (!req) return -1;
    
    // 解码用户名和密码
    buffer_read_string(buffer, req->username, sizeof(req->username));
    buffer_read_string(buffer, req->password, sizeof(req->password));
    
    msg->body = req;
    msg->body_size = sizeof(LoginRequest_t);
    
    return 0;
}

// 注册协议
int main(void) {
    ProtocolManager_t* mgr = protocol_manager_create();
    
    // 注册登录协议
    REGISTER_PROTOCOL(mgr, 0x0001, "Login", 1,
                       encode_login_request, decode_login_request);
    
    // 注册其他协议...
    
    protocol_manager_destroy(mgr);
    return 0;
}
```

### 6.2 编码消息

```c
void send_login_request(ProtocolManager_t* mgr, uint64_t conn_id,
                        const char* username, const char* password) {
    // 创建请求
    LoginRequest_t req;
    req.protocol_id = 0x0001;
    req.version = 1;
    strncpy(req.username, username, sizeof(req.username));
    strncpy(req.password, password, sizeof(req.password));
    
    // 创建消息
    Message_t* msg = message_create_with_conn(0x0001, &req, sizeof(req), conn_id);
    
    // 编码到ByteBuffer
    ByteBuffer_t* buffer = byte_buffer_create();
    protocol_manager_encode(mgr, msg, buffer);
    
    // 发送
    async_network_send_buffer(network, conn_id, buffer, NULL, NULL);
    
    // 清理
    byte_buffer_destroy(buffer);
    message_destroy(msg);
}
```

### 6.3 解码消息

```c
void on_message_received(uint64_t conn_id, const ByteBuffer_t* buffer, void* user_data) {
    ProtocolManager_t* mgr = (ProtocolManager_t*)user_data;
    
    // 解码消息头
    ProtocolHeader_t header;
    const uint8_t* data = byte_buffer_data(buffer);
    size_t size = byte_buffer_size(buffer);
    
    ByteBuffer_t* view = byte_buffer_view(data, size);
    protocol_decode_header(view, &header);
    
    // 根据协议ID解码
    switch (header.protocol_id) {
        case 0x0001:  // 登录协议
            {
                Message_t* msg = message_create(header.protocol_id,
                                                 NULL, 0,
                                                 conn_id);
                msg->version = header.version;
                msg->seq = header.seq;
                
                protocol_manager_decode(mgr, view, msg);
                
                // 处理消息
                handle_login(msg);
                
                message_destroy(msg);
            }
            break;
            
        case 0x0002:  // 其他协议
            {
                // ...
            }
            break;
    }
    
    byte_buffer_destroy(view);
}
```

### 6.4 协议测试

```c
void test_login_protocol(void) {
    ProtocolManager_t* mgr = protocol_manager_create();
    
    REGISTER_PROTOCOL(mgr, 0x0001, "Login", 1,
                       encode_login_request, decode_login_request);
    
    // 创建测试消息
    LoginRequest_t req;
    req.protocol_id = 0x0001;
    req.version = 1;
    strncpy(req.username, "testuser", sizeof(req.username));
    strncpy(req.password, "password", sizeof(req.password));
    
    Message_t* msg = message_create(0x0001, &req, sizeof(req));
    
    // 编码测试消息
    ByteBuffer_t* buffer = byte_buffer_create();
    protocol_encode_test_message(msg, buffer);
    
    // 验证编码
    assert(byte_buffer_size(buffer) > 0);
    
    // 解码测试消息
    Message_t* decoded = message_create(0, NULL, 0);
    protocol_decode_test_message(buffer, decoded);
    
    // 验证解码
    assert(decoded->protocol_id == msg->protocol_id);
    LoginRequest_t* decoded_req = (LoginRequest_t*)decoded->body;
    assert(strcmp(decoded_req->username, req.username) == 0);
    
    // 清理
    byte_buffer_destroy(buffer);
    message_destroy(msg);
    message_destroy(decoded);
    
    protocol_manager_destroy(mgr);
}
```

## 7. 性能优化

### 7.1 零拷贝

- ByteBuffer：直接编码到缓冲区
- 引用传递：避免消息体拷贝
- 内存池：复用Message对象

### 7.2 批量编解码

- 批量编码：一次编码多个消息
- 流式解码：边读边解码
- 协议复用：编解码器复用

### 7.3 内存优化

- 对象池：复用Message和ByteBuffer
- 预分配：预分配缓冲区
- 内存对齐：优化缓存命中率

### 7.4 性能分析

- 编解码时间：测量编解码性能
- 内存使用：跟踪内存分配
- CPU使用：优化热点路径

## 8. 测试策略

### 8.1 单元测试

```c
void test_protocol_registration(void) {
    ProtocolManager_t* mgr = protocol_manager_create();
    
    // 注册协议
    int ret = protocol_manager_register(mgr, 0x0001, "Test", 1,
                                       encode_dummy, decode_dummy,
                                       sizeof(ProtocolHeader_t));
    assert(ret == 0);
    
    // 获取协议
    ProtocolCodec_t* codec = protocol_manager_get_codec(mgr, 0x0001);
    assert(codec != NULL);
    assert(codec->protocol_id == 0x0001);
    
    // 注销协议
    ret = protocol_manager_unregister(mgr, 0x0001);
    assert(ret == 0);
    
    protocol_manager_destroy(mgr);
}
```

### 8.2 集成测试

```c
void test_protocol_roundtrip(void) {
    ProtocolManager_t* mgr = protocol_manager_create();
    
    // 注册协议
    REGISTER_PROTOCOL(mgr, 0x0001, "Test", 1,
                       encode_test, decode_test,
                       sizeof(ProtocolHeader_t));
    
    // 编码
    Message_t* msg = create_test_message();
    ByteBuffer_t* buffer = byte_buffer_create();
    protocol_manager_encode(mgr, msg, buffer);
    
    // 解码
    Message_t* decoded = message_create(0, NULL, 0);
    protocol_manager_decode(mgr, buffer, decoded);
    
    // 验证
    assert(msg->protocol_id == decoded->protocol_id);
    assert(msg->body_size == decoded->body_size);
    assert(memcmp(msg->body, decoded->body, msg->body_size) == 0);
    
    // 清理
    byte_buffer_destroy(buffer);
    message_destroy(msg);
    message_destroy(decoded);
    
    protocol_manager_destroy(mgr);
}
```

### 8.3 性能测试

```c
void test_protocol_performance(void) {
    ProtocolManager_t* mgr = protocol_manager_create();
    
    REGISTER_PROTOCOL(mgr, 0x0001, "Test", 1,
                       encode_test, decode_test,
                       sizeof(ProtocolHeader_t));
    
    // 性能测试
    const int COUNT = 1000000;
    
    uint64_t start = platform_get_current_time_us();
    
    // 编码100万个消息
    for (int i = 0; i < COUNT; ++i) {
        Message_t* msg = create_test_message();
        ByteBuffer_t* buffer = byte_buffer_create();
        
        protocol_manager_encode(mgr, msg, buffer);
        
        byte_buffer_destroy(buffer);
        message_destroy(msg);
    }
    
    uint64_t encode_time = platform_get_current_time_us() - start;
    
    start = platform_get_current_time_us();
    
    // 解码100万个消息
    for (int i = 0; i < COUNT; ++i) {
        Message_t* msg = create_test_message();
        ByteBuffer_t* buffer = byte_buffer_create();
        
        protocol_manager_encode(mgr, msg, buffer);
        
        Message_t* decoded = message_create(0, NULL, 0);
        protocol_manager_decode(mgr, buffer, decoded);
        
        byte_buffer_destroy(buffer);
        message_destroy(decoded);
        message_destroy(msg);
    }
    
    uint64_t decode_time = platform_get_current_time_us() - start;
    
    printf("Encode %d messages: %lu us (%.0f msg/ms)\n",
           COUNT, encode_time, (double)COUNT / (encode_time / 1000.0));
    printf("Decode %d messages: %lu us (%.0f msg/ms)\n",
           COUNT, decode_time, (double)COUNT / (decode_time / 1000.0));
    
    protocol_manager_destroy(mgr);
}
```

## 9. 未来扩展

### 9.1 计划功能

- 内置编解码器：JSON/XML/protobuf支持
- 协议自动生成：从IDL自动生成编解码器
- 协议版本管理：自动版本协商
- 压缩支持：内置zlib/zstd压缩

### 9.2 性能优化

- SIMD优化：批量编解码优化
- 零分配：完全零拷贝编解码
- 协议缓存：编解码结果缓存
- 并行编解码：支持多线程编解码
