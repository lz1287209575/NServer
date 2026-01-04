# ByteBuffer 模块设计文档

## 1. 模块概述

**模块名称**：ByteBuffer  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/byte_buffer.h`, `src/stdlib/src/byte_buffer.c`  
**职责**：提供字节缓冲区实现（读写指针）

### 1.1 设计目标

- 读写分离：独立的读写指针
- 自动扩容：自动管理缓冲区容量
- 零拷贝：支持零拷贝操作
- 多种数据类型：支持基本数据类型读写

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 读写字节 | 读写字节数组 |
| 读写基本类型 | 读写int、float、double等 |
| 读写String | 读写字符串 |
| 标记操作 | 标记/重置读写位置 |
| 零拷贝 | 获取原始指针进行操作 |

## 2. 数据结构设计

### 2.1 ByteBuffer结构

```c
typedef struct ByteBuffer {
    uint8_t* buffer;       // 数据缓冲区
    uint64_t capacity;     // 缓冲区容量
    uint64_t reader_index;  // 读位置
    uint64_t writer_index;  // 写位置
} ByteBuffer_t;
```

### 2.2 ByteBuffer的内存布局

```
ByteBuffer_t
├── buffer ──────> [byte0][byte1][byte2][byte3][byte4][byte5][unused...]
├── capacity (8)
├── reader_index (2) ──────> 指向byte2
└── writer_index (5) ──────> 指向byte5（下一个写入位置）

Buffer layout:
[ readable ][ writable ]
  reader      writer
    ^           ^
    |           |
[byte0][byte1] [byte2][byte3][byte4] [unused...]
    ↓             ↓
 readable data  writable space
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建ByteBuffer
ByteBuffer_t* byte_buffer_create(uint64_t initial_capacity);

// 从字节数组创建
ByteBuffer_t* byte_buffer_from_bytes(const uint8_t* bytes, uint64_t length);

// 从String创建
ByteBuffer_t* byte_buffer_from_string(const String_t* str);

// 销毁ByteBuffer
void byte_buffer_destroy(ByteBuffer_t* buffer);
```

### 3.2 基本操作

```c
// 获取容量
uint64_t byte_buffer_capacity(const ByteBuffer_t* buffer);

// 获取可读字节数
uint64_t byte_buffer_readable_bytes(const ByteBuffer_t* buffer);

// 获取可写字节数
uint64_t byte_buffer_writable_bytes(const ByteBuffer_t* buffer);

// 判断是否有数据可读
bool byte_buffer_is_readable(const ByteBuffer_t* buffer, uint64_t length);

// 判断是否有空间可写
bool byte_buffer_is_writable(const ByteBuffer_t* buffer, uint64_t length);

// 清空缓冲区（保留容量）
void byte_buffer_clear(ByteBuffer_t* buffer);

// 重置读写指针
void byte_buffer_reset(ByteBuffer_t* buffer);

// 压缩缓冲区（移动可读数据到开头）
void byte_buffer_compact(ByteBuffer_t* buffer);
```

### 3.3 读取操作

```c
// 读取字节
uint8_t byte_buffer_read_byte(ByteBuffer_t* buffer);

// 读取字节数组
uint64_t byte_buffer_read_bytes(ByteBuffer_t* buffer, uint8_t* out, uint64_t length);

// 读取int16（小端序）
int16_t byte_buffer_read_int16(ByteBuffer_t* buffer);

// 读取uint16（小端序）
uint16_t byte_buffer_read_uint16(ByteBuffer_t* buffer);

// 读取int32（小端序）
int32_t byte_buffer_read_int32(ByteBuffer_t* buffer);

// 读取uint32（小端序）
uint32_t byte_buffer_read_uint32(ByteBuffer_t* buffer);

// 读取int64（小端序）
int64_t byte_buffer_read_int64(ByteBuffer_t* buffer);

// 读取uint64（小端序）
uint64_t byte_buffer_read_uint64(ByteBuffer_t* buffer);

// 读取float（小端序）
float byte_buffer_read_float(ByteBuffer_t* buffer);

// 读取double（小端序）
double byte_buffer_read_double(ByteBuffer_t* buffer);

// 读取String（先读长度，再读数据）
String_t* byte_buffer_read_string(ByteBuffer_t* buffer);

// 读取StringView（零拷贝）
StringView_t byte_buffer_read_string_view(ByteBuffer_t* buffer);

// 跳过指定字节数
void byte_buffer_skip_bytes(ByteBuffer_t* buffer, uint64_t length);

// 回退指定字节数
void byte_buffer_rewind_bytes(ByteBuffer_t* buffer, uint64_t length);
```

### 3.4 写入操作

```c
// 写入字节
int byte_buffer_write_byte(ByteBuffer_t* buffer, uint8_t value);

// 写入字节数组
int byte_buffer_write_bytes(ByteBuffer_t* buffer, const uint8_t* bytes, uint64_t length);

// 写入int16（小端序）
int byte_buffer_write_int16(ByteBuffer_t* buffer, int16_t value);

// 写入uint16（小端序）
int byte_buffer_write_uint16(ByteBuffer_t* buffer, uint16_t value);

// 写入int32（小端序）
int byte_buffer_write_int32(ByteBuffer_t* buffer, int32_t value);

// 写入uint32（小端序）
int byte_buffer_write_uint32(ByteBuffer_t* buffer, uint32_t value);

// 写入int64（小端序）
int byte_buffer_write_int64(ByteBuffer_t* buffer, int64_t value);

// 写入uint64（小端序）
int byte_buffer_write_uint64(ByteBuffer_t* buffer, uint64_t value);

// 写入float（小端序）
int byte_buffer_write_float(ByteBuffer_t* buffer, float value);

// 写入double（小端序）
int byte_buffer_write_double(ByteBuffer_t* buffer, double value);

// 写入String（先写长度，再写数据）
int byte_buffer_write_string(ByteBuffer_t* buffer, const String_t* str);

// 写入C字符串
int byte_buffer_write_cstr(ByteBuffer_t* buffer, const char* cstr);

// 写入StringView
int byte_buffer_write_string_view(ByteBuffer_t* buffer, const StringView_t* view);
```

### 3.5 标记操作

```c
// 标记读位置
uint64_t byte_buffer_mark_reader_index(ByteBuffer_t* buffer);

// 标记写位置
uint64_t byte_buffer_mark_writer_index(ByteBuffer_t* buffer);

// 重置到标记的读位置
void byte_buffer_reset_reader_index(ByteBuffer_t* buffer, uint64_t mark);

// 重置到标记的写位置
void byte_buffer_reset_writer_index(ByteBuffer_t* buffer, uint64_t mark);
```

### 3.6 零拷贝操作

```c
// 获取可读数据的指针（零拷贝）
const uint8_t* byte_buffer_get_readable_pointer(const ByteBuffer_t* buffer, uint64_t* out_length);

// 获取可写空间的指针（零拷贝）
uint8_t* byte_buffer_get_writable_pointer(ByteBuffer_t* buffer, uint64_t* out_length);

// 通知已写入指定字节数
void byte_buffer_writer_index_advanced(ByteBuffer_t* buffer, uint64_t length);
```

### 3.7 字节序操作

```c
// 读取int16（大端序）
int16_t byte_buffer_read_int16_be(ByteBuffer_t* buffer);

// 读取uint16（大端序）
uint16_t byte_buffer_read_uint16_be(ByteBuffer_t* buffer);

// 读取int32（大端序）
int32_t byte_buffer_read_int32_be(ByteBuffer_t* buffer);

// 读取uint32（大端序）
uint32_t byte_buffer_read_uint32_be(ByteBuffer_t* buffer);

// 写入int16（大端序）
int byte_buffer_write_int16_be(ByteBuffer_t* buffer, int16_t value);

// 写入uint16（大端序）
int byte_buffer_write_uint16_be(ByteBuffer_t* buffer, uint16_t value);

// 写入int32（大端序）
int byte_buffer_write_int32_be(ByteBuffer_t* buffer, int32_t value);

// 写入uint32（大端序）
int byte_buffer_write_uint32_be(ByteBuffer_t* buffer, uint32_t value);
```

## 4. 架构设计

### 4.1 ByteBuffer模块架构

```
┌─────────────────────────────────────────────────┐
│           ByteBuffer Module                     │
├─────────────────────────────────────────────────┤
│  Buffer Creation/Destroy                       │
│  - byte_buffer_create()                        │
│  - byte_buffer_destroy()                       │
├─────────────────────────────────────────────────┤
│  Read Operations                               │
│  - read_byte(), read_int32(), read_string()     │
├─────────────────────────────────────────────────┤
│  Write Operations                              │
│  - write_byte(), write_int32(), write_string()  │
├─────────────────────────────────────────────────┤
│  Buffer Management                              │
│  - clear(), compact(), mark/reset              │
├─────────────────────────────────────────────────┤
│  Zero-Copy Operations                          │
│  - get_readable_pointer()                      │
│  - get_writable_pointer()                     │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
MemoryAllocator   uint8_t[]
  (allocation)    (buffer)
```

### 4.2 读写指针机制

```
Initial state:
Buffer: [                ] (empty)
         ^                ^
         R                W

After writing "Hello":
Buffer: [Hello           ]
         ^    ^           ^
         R    W           W

After reading "Hel":
Buffer: [Hello           ]
              ^          ^
              R          W

After compact:
Buffer: [lo              ]
         ^   ^
         R   W
```

## 5. 实现细节

### 5.1 确保容量

```c
static int ensure_capacity(ByteBuffer_t* buffer, uint64_t required) {
    if (buffer->writer_index + required <= buffer->capacity) {
        return 0;
    }
    
    // 先尝试压缩
    byte_buffer_compact(buffer);
    
    // 再次检查
    if (buffer->writer_index + required <= buffer->capacity) {
        return 0;
    }
    
    // 扩容
    uint64_t new_capacity = buffer->capacity * 2;
    uint64_t needed = buffer->writer_index + required;
    if (new_capacity < needed) {
        new_capacity = needed;
    }
    
    uint8_t* new_buffer = realloc(buffer->buffer, new_capacity);
    if (!new_buffer) {
        return -1;
    }
    
    buffer->buffer = new_buffer;
    buffer->capacity = new_capacity;
    
    return 0;
}
```

### 5.2 写入int32（小端序）

```c
int byte_buffer_write_int32(ByteBuffer_t* buffer, int32_t value) {
    if (ensure_capacity(buffer, 4) != 0) {
        return -1;
    }
    
    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 16) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 24) & 0xFF;
    
    return 0;
}
```

### 5.3 读取int32（小端序）

```c
int32_t byte_buffer_read_int32(ByteBuffer_t* buffer) {
    if (buffer->reader_index + 4 > buffer->writer_index) {
        return 0;
    }
    
    int32_t value = (int32_t)buffer->buffer[buffer->reader_index++] |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 8 |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 16 |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 24;
    
    return value;
}
```

### 5.4 写入String

```c
int byte_buffer_write_string(ByteBuffer_t* buffer, const String_t* str) {
    if (!str) {
        return byte_buffer_write_uint32(buffer, 0xFFFFFFFF);
    }
    
    uint64_t length = string_length(str);
    if (length > 0xFFFFFFFF) {
        return -1;
    }
    
    // 先写长度（uint32）
    if (byte_buffer_write_uint32(buffer, (uint32_t)length) != 0) {
        return -1;
    }
    
    // 再写字节数组
    return byte_buffer_write_bytes(buffer, (const uint8_t*)string_cstr(str), length);
}
```

### 5.5 读取String

```c
String_t* byte_buffer_read_string(ByteBuffer_t* buffer) {
    // 先读长度
    uint32_t length = byte_buffer_read_uint32(buffer);
    if (length == 0xFFFFFFFF) {
        return NULL;
    }
    
    // 检查是否有足够的数据
    if (buffer->reader_index + length > buffer->writer_index) {
        return NULL;
    }
    
    // 创建String
    String_t* str = string_from_bytes((const char*)buffer->buffer + buffer->reader_index, length);
    if (!str) {
        return NULL;
    }
    
    buffer->reader_index += length;
    return str;
}
```

### 5.6 压缩缓冲区

```c
void byte_buffer_compact(ByteBuffer_t* buffer) {
    if (buffer->reader_index == 0) {
        return;
    }
    
    uint64_t readable = byte_buffer_readable_bytes(buffer);
    
    // 移动数据到开头
    memmove(buffer->buffer, 
            buffer->buffer + buffer->reader_index, 
            readable);
    
    buffer->writer_index = readable;
    buffer->reader_index = 0;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "byte_buffer.h"

void basic_usage_example(void) {
    // 创建ByteBuffer
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 写入数据
    byte_buffer_write_byte(buffer, 0x01);
    byte_buffer_write_int32(buffer, 12345);
    byte_buffer_write_float(buffer, 3.14f);
    
    // 读取数据
    uint8_t b = byte_buffer_read_byte(buffer);
    int32_t i = byte_buffer_read_int32(buffer);
    float f = byte_buffer_read_float(buffer);
    
    printf("Byte: 0x%02X\n", b);
    printf("Int32: %d\n", i);
    printf("Float: %.2f\n", f);
    
    byte_buffer_destroy(buffer);
}
```

### 6.2 读写String

```c
void string_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 写入String
    String_t* str = string_from_cstr("Hello, World!");
    byte_buffer_write_string(buffer, str);
    
    // 读取String
    String_t* read_str = byte_buffer_read_string(buffer);
    printf("Read string: %s\n", string_cstr(read_str));
    
    string_destroy(str);
    string_destroy(read_str);
    byte_buffer_destroy(buffer);
}
```

### 6.3 压缩缓冲区

```c
void compact_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(16);
    
    // 写入数据
    byte_buffer_write_int32(buffer, 1);
    byte_buffer_write_int32(buffer, 2);
    byte_buffer_write_int32(buffer, 3);
    
    // 读取部分数据
    byte_buffer_read_int32(buffer);
    byte_buffer_read_int32(buffer);
    
    printf("Readable bytes: %lu\n", byte_buffer_readable_bytes(buffer));
    printf("Writable bytes: %lu\n", byte_buffer_writable_bytes(buffer));
    
    // 压缩缓冲区
    byte_buffer_compact(buffer);
    
    printf("After compact:\n");
    printf("Readable bytes: %lu\n", byte_buffer_readable_bytes(buffer));
    printf("Writable bytes: %lu\n", byte_buffer_writable_bytes(buffer));
    
    byte_buffer_destroy(buffer);
}
```

### 6.4 标记操作

```c
void mark_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 写入数据
    byte_buffer_write_int32(buffer, 1);
    byte_buffer_write_int32(buffer, 2);
    
    // 标记读位置
    uint64_t mark = byte_buffer_mark_reader_index(buffer);
    
    // 读取一些数据
    int32_t value1 = byte_buffer_read_int32(buffer);
    printf("Value1: %d\n", value1);
    
    // 回退到标记位置
    byte_buffer_reset_reader_index(buffer, mark);
    
    // 再次读取
    int32_t value2 = byte_buffer_read_int32(buffer);
    printf("Value2: %d\n", value2);
    
    byte_buffer_destroy(buffer);
}
```

### 6.5 零拷贝操作

```c
void zero_copy_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 写入数据
    byte_buffer_write_bytes(buffer, (const uint8_t*)"Hello", 5);
    
    // 零拷贝读取
    uint64_t length;
    const uint8_t* data = byte_buffer_get_readable_pointer(buffer, &length);
    printf("Data: %.*s\n", (int)length, (const char*)data);
    
    // 零拷贝写入
    uint8_t* writable;
    byte_buffer_get_writable_pointer(buffer, &length);
    memcpy(writable, ", World!", 8);
    byte_buffer_writer_index_advanced(buffer, 8);
    
    byte_buffer_destroy(buffer);
}
```

### 6.6 字节序转换

```c
void endianness_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 写入小端序
    byte_buffer_write_int32(buffer, 0x12345678);
    
    // 读取大端序
    byte_buffer_reset(buffer);
    int32_t value_be = byte_buffer_read_int32_be(buffer);
    printf("Big endian: 0x%08X\n", value_be);
    
    // 读取小端序
    byte_buffer_reset(buffer);
    int32_t value_le = byte_buffer_read_int32(buffer);
    printf("Little endian: 0x%08X\n", value_le);
    
    byte_buffer_destroy(buffer);
}
```

### 6.7 网络协议编解码

```c
void network_protocol_example(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    // 编码消息
    byte_buffer_write_uint32(buffer, 0x12345678);  // 消息头
    byte_buffer_write_uint32(buffer, 100);          // 消息ID
    byte_buffer_write_string(buffer, string_from_cstr("Hello"));  // 消息体
    
    // 解码消息
    uint32_t header = byte_buffer_read_uint32(buffer);
    uint32_t msg_id = byte_buffer_read_uint32(buffer);
    String_t* body = byte_buffer_read_string(buffer);
    
    printf("Header: 0x%08X\n", header);
    printf("Message ID: %u\n", msg_id);
    printf("Body: %s\n", string_cstr(body));
    
    string_destroy(body);
    byte_buffer_destroy(buffer);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| read_byte() | O(1) | 读取字节 |
| write_byte() | O(1) | 写入字节 |
| read_int32() | O(1) | 读取int32 |
| write_int32() | O(1) | 写入int32 |
| compact() | O(n) | 压缩缓冲区 |
| clear() | O(1) | 清空缓冲区 |

### 7.2 空间复杂度

- **空间复杂度**：O(n)
- **内存开销**：仅数据缓冲区

### 7.3 优化策略

- **批量写入**：`write_bytes()`比多次`write_byte()`高效
- **零拷贝**：`get_readable_pointer()`和`get_writable_pointer()`避免拷贝
- **延迟压缩**：仅在需要时才压缩缓冲区

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 写入数据             │                    │
    │ write_int32()        │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **ByteBuffer本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的ByteBuffer

## 9. 测试策略

### 9.1 单元测试

```c
void test_byte_buffer_basic(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    byte_buffer_write_byte(buffer, 0x01);
    byte_buffer_write_int32(buffer, 0x12345678);
    
    assert(byte_buffer_read_byte(buffer) == 0x01);
    assert(byte_buffer_read_int32(buffer) == 0x12345678);
    
    byte_buffer_destroy(buffer);
}

void test_byte_buffer_string(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024);
    
    String_t* str = string_from_cstr("Hello");
    byte_buffer_write_string(buffer, str);
    
    String_t* read_str = byte_buffer_read_string(buffer);
    assert(string_equals(read_str, str));
    
    string_destroy(str);
    string_destroy(read_str);
    byte_buffer_destroy(buffer);
}

void test_byte_buffer_compact(void) {
    ByteBuffer_t* buffer = byte_buffer_create(16);
    
    byte_buffer_write_int32(buffer, 1);
    byte_buffer_write_int32(buffer, 2);
    byte_buffer_write_int32(buffer, 3);
    
    byte_buffer_read_int32(buffer);
    byte_buffer_compact(buffer);
    
    assert(byte_buffer_readable_bytes(buffer) == 8);
    assert(byte_buffer_reader_index(buffer) == 0);
    
    byte_buffer_destroy(buffer);
}
```

### 9.2 性能测试

```c
void test_byte_buffer_performance(void) {
    ByteBuffer_t* buffer = byte_buffer_create(1024 * 1024);
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 1000000; ++i) {
        byte_buffer_write_int32(buffer, i);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 1M writes\n", end - start);
    
    byte_buffer_destroy(buffer);
}
```

### 9.3 边界测试

```c
void test_byte_buffer_edge_cases(void) {
    ByteBuffer_t* buffer = byte_buffer_create(16);
    
    // 空缓冲区
    assert(byte_buffer_readable_bytes(buffer) == 0);
    assert(byte_buffer_writable_bytes(buffer) == 16);
    
    // 超出容量自动扩容
    for (int i = 0; i < 100; ++i) {
        byte_buffer_write_byte(buffer, i);
    }
    assert(buffer->capacity >= 100);
    
    // 读取超出范围
    byte_buffer_reset(buffer);
    assert(byte_buffer_read_byte(buffer) == 0);
    
    byte_buffer_destroy(buffer);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 直接I/O：支持从文件描述符直接读写
- 内存映射：支持mmap
- 引用计数：支持共享缓冲区
- 自定义分配器：支持自定义内存分配器

### 10.2 性能优化

- SIMD加速：批量拷贝操作
- 预取：优化内存访问模式
- 无锁实现：无锁队列（LockFreeQueue）
