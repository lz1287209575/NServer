# StringBuilder 模块设计文档

## 1. 模块概述

**模块名称**：StringBuilder  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/string_builder.h`, `src/stdlib/src/string_builder.c`  
**职责**：提供高效的字符串构建器实现

### 1.1 设计目标

- 高性能：预分配内存，避免频繁分配
- 简洁易用：链式API，流畅的编程体验
- 自动扩容：智能内存管理
- 与String配合：无缝转换为String

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 字符串构建 | 链式追加各种数据类型 |
| 格式化追加 | 支持printf风格的格式化 |
| 预分配 | 避免频繁内存分配 |
| 转换String | 转换为String对象 |

## 2. 数据结构设计

### 2.1 StringBuilder结构

```c
typedef struct StringBuilder {
    char* buffer;         // 缓冲区
    uint64_t capacity;    // 容量
    uint64_t length;      // 当前长度
} StringBuilder_t;
```

### 2.2 StringBuilder的内存布局

```
StringBuilder_t
├── buffer ──────> [H][e][l][l][o][ ][\0][unused...]
├── capacity (16)
└── length (6)
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建StringBuilder（指定初始容量）
StringBuilder_t* string_builder_create(uint64_t initial_capacity);

// 创建StringBuilder（默认初始容量16）
StringBuilder_t* string_builder_create_default(void);

// 销毁StringBuilder
void string_builder_destroy(StringBuilder_t* builder);
```

### 3.2 基本操作

```c
// 获取当前长度
uint64_t string_builder_length(const StringBuilder_t* builder);

// 获取当前容量
uint64_t string_builder_capacity(const StringBuilder_t* builder);

// 判断是否为空
bool string_builder_is_empty(const StringBuilder_t* builder);

// 清空内容（保留容量）
void string_builder_clear(StringBuilder_t* builder);

// 清空内容并释放多余内存
void string_builder_shrink_to_fit(StringBuilder_t* builder);
```

### 3.3 追加操作

```c
// 追加C字符串
StringBuilder_t* string_builder_append_cstr(StringBuilder_t* builder, const char* cstr);

// 追加字符
StringBuilder_t* string_builder_append_char(StringBuilder_t* builder, char c);

// 追加字符串
StringBuilder_t* string_builder_append_string(StringBuilder_t* builder, const String_t* str);

// 追加字符串视图
StringBuilder_t* string_builder_append_view(StringBuilder_t* builder, const StringView_t* view);

// 追加字节数组
StringBuilder_t* string_builder_append_bytes(StringBuilder_t* builder, const char* bytes, uint64_t length);

// 追加整数
StringBuilder_t* string_builder_append_int(StringBuilder_t* builder, int value);

// 追加无符号整数
StringBuilder_t* string_builder_append_uint(StringBuilder_t* builder, uint64_t value);

// 追加浮点数
StringBuilder_t* string_builder_append_double(StringBuilder_t* builder, double value);

// 追加布尔值
StringBuilder_t* string_builder_append_bool(StringBuilder_t* builder, bool value);
```

### 3.4 格式化追加

```c
// 追加格式化字符串（printf风格）
StringBuilder_t* string_builder_append_format(StringBuilder_t* builder, const char* format, ...);

// 追加格式化字符串（va_list版本）
StringBuilder_t* string_builder_append_format_v(StringBuilder_t* builder, const char* format, va_list args);
```

### 3.5 插入操作

```c
// 在指定位置插入C字符串
StringBuilder_t* string_builder_insert_cstr(StringBuilder_t* builder, uint64_t pos, const char* cstr);

// 在指定位置插入字符
StringBuilder_t* string_builder_insert_char(StringBuilder_t* builder, uint64_t pos, char c);
```

### 3.6 删除操作

```c
// 删除指定范围的字符
StringBuilder_t* string_builder_remove_range(StringBuilder_t* builder, uint64_t start, uint64_t length);

// 删除末尾的字符
StringBuilder_t* string_builder_remove_last(StringBuilder_t* builder);

// 删除前缀
StringBuilder_t* string_builder_remove_prefix(StringBuilder_t* builder, const char* prefix);

// 删除后缀
StringBuilder_t* string_builder_remove_suffix(StringBuilder_t* builder, const char* suffix);

// 替换子串
StringBuilder_t* string_builder_replace_range(StringBuilder_t* builder, uint64_t start, uint64_t length, const char* replacement);
```

### 3.7 转换操作

```c
// 转换为C字符串（必须以\0结尾）
const char* string_builder_cstr(StringBuilder_t* builder);

// 转换为String（转移所有权）
String_t* string_builder_to_string(StringBuilder_t* builder);

// 复制为String（保留builder）
String_t* string_builder_to_string_copy(const StringBuilder_t* builder);

// 复制内容到缓冲区
int string_builder_copy_to_buffer(const StringBuilder_t* builder, char* buffer, uint64_t buffer_size);
```

### 3.8 容量管理

```c
// 确保容量
int string_builder_ensure_capacity(StringBuilder_t* builder, uint64_t required_capacity);

// 预留容量
int string_builder_reserve(StringBuilder_t* builder, uint64_t new_capacity);

// 收缩到合适容量
int string_builder_shrink(StringBuilder_t* builder);
```

## 4. 架构设计

### 4.1 StringBuilder模块架构

```
┌─────────────────────────────────────────────────┐
│            StringBuilder Module                  │
├─────────────────────────────────────────────────┤
│  Builder Creation/Destroy                       │
│  - string_builder_create()                      │
│  - string_builder_destroy()                     │
├─────────────────────────────────────────────────┤
│  Chainable Append Operations                    │
│  - append_cstr(), append_char(), append_int()   │
│  - append_format()                              │
├─────────────────────────────────────────────────┤
│  Insert/Remove Operations                       │
│  - insert_cstr(), remove_range()                │
├─────────────────────────────────────────────────┤
│  String Conversion                              │
│  - to_string(), to_string_copy()                │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
 StringView        String
 (input)          (output)
```

### 4.2 链式调用设计

```c
StringBuilder_t* builder = string_builder_create(64);
string_builder_append_cstr(builder, "Hello, ")
                ->append_uint(builder, 42)
                ->append_cstr(builder, "!");
String_t* result = string_builder_to_string(builder);
```

## 5. 实现细节

### 5.1 自动扩容

```c
static int ensure_capacity(StringBuilder_t* builder, uint64_t required) {
    if (builder->capacity >= required + 1) {
        return 0;
    }
    
    // 翻倍扩容策略
    uint64_t new_capacity = builder->capacity * 2;
    if (new_capacity < required + 1) {
        new_capacity = required + 1;
    }
    
    char* new_buffer = realloc(builder->buffer, new_capacity);
    if (!new_buffer) {
        return -1;
    }
    
    builder->buffer = new_buffer;
    builder->capacity = new_capacity;
    return 0;
}
```

### 5.2 追加C字符串

```c
StringBuilder_t* string_builder_append_cstr(StringBuilder_t* builder, const char* cstr) {
    if (!cstr) {
        return builder;
    }
    
    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) {
        return builder;
    }
    
    if (ensure_capacity(builder, builder->length + cstr_len) != 0) {
        return builder;
    }
    
    memcpy(builder->buffer + builder->length, cstr, cstr_len);
    builder->length += cstr_len;
    builder->buffer[builder->length] = '\0';
    
    return builder;
}
```

### 5.3 追加整数

```c
StringBuilder_t* string_builder_append_int(StringBuilder_t* builder, int value) {
    char temp[32];
    int len = snprintf(temp, sizeof(temp), "%d", value);
    
    if (len <= 0) {
        return builder;
    }
    
    return string_builder_append_bytes(builder, temp, len);
}
```

### 5.4 格式化追加

```c
StringBuilder_t* string_builder_append_format_v(StringBuilder_t* builder, const char* format, va_list args) {
    if (!format) {
        return builder;
    }
    
    // 第一次尝试：估算所需空间
    va_list args_copy;
    va_copy(args_copy, args);
    int estimated_len = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);
    
    if (estimated_len < 0) {
        return builder;
    }
    
    // 确保容量
    uint64_t required = builder->length + estimated_len;
    if (ensure_capacity(builder, required) != 0) {
        return builder;
    }
    
    // 第二次尝试：实际写入
    int actual_len = vsnprintf(builder->buffer + builder->length, 
                                 builder->capacity - builder->length, 
                                 format, args);
    
    if (actual_len < 0) {
        return builder;
    }
    
    builder->length += actual_len;
    builder->buffer[builder->length] = '\0';
    
    return builder;
}

StringBuilder_t* string_builder_append_format(StringBuilder_t* builder, const char* format, ...) {
    va_list args;
    va_start(args, format);
    StringBuilder_t* result = string_builder_append_format_v(builder, format, args);
    va_end(args);
    return result;
}
```

### 5.5 插入操作

```c
StringBuilder_t* string_builder_insert_cstr(StringBuilder_t* builder, uint64_t pos, const char* cstr) {
    if (!cstr) {
        return builder;
    }
    
    if (pos > builder->length) {
        pos = builder->length;
    }
    
    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) {
        return builder;
    }
    
    if (ensure_capacity(builder, builder->length + cstr_len) != 0) {
        return builder;
    }
    
    // 移动现有数据
    memmove(builder->buffer + pos + cstr_len, builder->buffer + pos, builder->length - pos);
    
    // 插入新数据
    memcpy(builder->buffer + pos, cstr, cstr_len);
    builder->length += cstr_len;
    builder->buffer[builder->length] = '\0';
    
    return builder;
}
```

### 5.6 转换为String

```c
String_t* string_builder_to_string(StringBuilder_t* builder) {
    String_t* str = (String_t*)malloc(sizeof(String_t));
    if (!str) {
        return NULL;
    }
    
    str->data = builder->buffer;
    str->length = builder->length;
    str->capacity = builder->capacity;
    
    // 转移所有权
    builder->buffer = NULL;
    builder->capacity = 0;
    builder->length = 0;
    
    return str;
}

String_t* string_builder_to_string_copy(const StringBuilder_t* builder) {
    return string_from_bytes(builder->buffer, builder->length);
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "string_builder.h"

void basic_usage_example(void) {
    // 创建builder
    StringBuilder_t* builder = string_builder_create_default();
    
    // 追加各种类型
    string_builder_append_cstr(builder, "Player: ");
    string_builder_append_uint(builder, 100);
    string_builder_append_cstr(builder, ", HP: ");
    string_builder_append_int(builder, 95);
    
    // 转换为String
    String_t* result = string_builder_to_string(builder);
    printf("%s\n", string_cstr(result));
    
    string_destroy(result);
}
```

### 6.2 链式调用

```c
void chain_call_example(void) {
    StringBuilder_t* builder = string_builder_create_default();
    
    // 链式调用
    string_builder_append_cstr(builder, "Hello, ")
                ->append_char(builder, 'W')
                ->append_cstr(builder, "orld!")
                ->append_uint(builder, 42);
    
    String_t* result = string_builder_to_string(builder);
    printf("%s\n", string_cstr(result));
    
    string_destroy(result);
}
```

### 6.3 格式化字符串

```c
void format_example(void) {
    StringBuilder_t* builder = string_builder_create_default();
    
    // 格式化追加
    string_builder_append_format(builder, "Player %s (Level %d)\n", "Alice", 10);
    string_builder_append_format(builder, "HP: %d/%d\n", 95, 100);
    string_builder_append_format(builder, "Score: %.2f\n", 1234.567);
    
    String_t* result = string_builder_to_string(builder);
    printf("%s\n", string_cstr(result));
    
    string_destroy(result);
}
```

### 6.4 预分配性能优化

```c
void preallocate_example(void) {
    // 预分配足够大的容量，避免频繁扩容
    StringBuilder_t* builder = string_builder_create(1024);
    
    for (int i = 0; i < 100; ++i) {
        string_builder_append_format(builder, "Item %d: %s\n", i, "Description");
    }
    
    String_t* result = string_builder_to_string(builder);
    printf("Total length: %lu\n", string_length(result));
    
    string_destroy(result);
}
```

### 6.5 插入和删除

```c
void insert_remove_example(void) {
    StringBuilder_t* builder = string_builder_create_default();
    
    // 初始内容
    string_builder_append_cstr(builder, "World!");
    
    // 在开头插入
    string_builder_insert_cstr(builder, 0, "Hello, ");
    printf("After insert: %s\n", string_builder_cstr(builder));
    
    // 删除后缀
    string_builder_remove_suffix(builder, "!");
    printf("After remove suffix: %s\n", string_builder_cstr(builder));
    
    // 替换范围
    string_builder_replace_range(builder, 0, 5, "Hi");
    printf("After replace: %s\n", string_builder_cstr(builder));
    
    string_builder_destroy(builder);
}
```

### 6.6 JSON构建

```c
void build_json_example(void) {
    StringBuilder_t* builder = string_builder_create_default();
    
    // 构建JSON
    string_builder_append_cstr(builder, "{\n");
    string_builder_append_cstr(builder, "  \"player\": {\n");
    string_builder_append_cstr(builder, "    \"name\": \"Alice\",\n");
    string_builder_append_cstr(builder, "    \"level\": ");
    string_builder_append_int(builder, 10);
    string_builder_append_cstr(builder, ",\n");
    string_builder_append_cstr(builder, "    \"hp\": ");
    string_builder_append_int(builder, 95);
    string_builder_append_cstr(builder, "\n");
    string_builder_append_cstr(builder, "  }\n");
    string_builder_append_cstr(builder, "}\n");
    
    String_t* json = string_builder_to_string(builder);
    printf("%s\n", string_cstr(json));
    
    string_destroy(json);
}
```

### 6.7 日志构建

```c
void build_log_message(void) {
    StringBuilder_t* builder = string_builder_create_default();
    
    // 获取当前时间
    uint64_t timestamp = platform_get_current_time_ms();
    
    // 构建日志消息
    string_builder_append_cstr(builder, "[");
    string_builder_append_uint(builder, timestamp);
    string_builder_append_cstr(builder, "] ");
    string_builder_append_cstr(builder, "[INFO] ");
    string_builder_append_cstr(builder, "Player connected: ");
    string_builder_append_cstr(builder, "192.168.1.100");
    
    String_t* log = string_builder_to_string(builder);
    printf("%s\n", string_cstr(log));
    
    string_destroy(log);
}
```

### 6.8 性能对比

```c
void performance_comparison(void) {
    const int ITERATIONS = 100000;
    
    // StringBuilder方式
    uint64_t start = platform_get_current_time_us();
    for (int i = 0; i < ITERATIONS; ++i) {
        StringBuilder_t* builder = string_builder_create(64);
        string_builder_append_cstr(builder, "Hello, ");
        string_builder_append_int(builder, i);
        string_builder_append_cstr(builder, "!");
        String_t* str = string_builder_to_string(builder);
        string_destroy(str);
    }
    uint64_t builder_time = platform_get_current_time_us() - start;
    
    // String方式
    start = platform_get_current_time_us();
    for (int i = 0; i < ITERATIONS; ++i) {
        String_t* str = string_from_cstr("Hello, ");
        string_append_format(str, "%d", i);
        string_append_cstr(str, "!");
        string_destroy(str);
    }
    uint64_t string_time = platform_get_current_time_us() - start;
    
    printf("StringBuilder time: %lu us\n", builder_time);
    printf("String time: %lu us\n", string_time);
    printf("Speedup: %.2fx\n", (double)string_time / builder_time);
}
```

## 7. 性能优化

### 7.1 内存策略

- **预分配**：避免频繁的realloc调用
- **翻倍扩容**：容量按2的倍数增长，减少分配次数
- **原地扩展**：尽可能利用realloc的原地扩展

### 7.2 写入优化

- **批量写入**：减少多次小的append操作
- **格式化优化**：vsnprintf两次调用（估算+实际写入）
- **零拷贝转换**：to_string()转移buffer所有权

### 7.3 性能对比

| 操作 | StringBuilder | String | 性能提升 |
|------|--------------|--------|---------|
| 追加100次字符串 | O(n) | O(n²) | 2-5x |
| 预分配后追加 | O(n) | O(n²) | 3-10x |
| 转换为String | O(1) | - | 零拷贝 |

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 创建builder          │                    │
    │ 追加数据             │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **StringBuilder本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的StringBuilder

## 9. 测试策略

### 9.1 单元测试

```c
void test_string_builder_basic(void) {
    StringBuilder_t* builder = string_builder_create_default();
    string_builder_append_cstr(builder, "Hello");
    string_builder_append_char(builder, ' ');
    string_builder_append_cstr(builder, "World!");
    
    assert(string_builder_length(builder) == 12);
    assert(strcmp(string_builder_cstr(builder), "Hello World!") == 0);
    
    string_builder_destroy(builder);
}

void test_string_builder_chain(void) {
    StringBuilder_t* builder = string_builder_create_default();
    string_builder_append_cstr(builder, "Hello")
                ->append_char(builder, ' ')
                ->append_cstr(builder, "World!");
    
    assert(string_builder_length(builder) == 12);
    
    string_builder_destroy(builder);
}

void test_string_builder_format(void) {
    StringBuilder_t* builder = string_builder_create_default();
    string_builder_append_format(builder, "Value: %d", 42);
    
    assert(strcmp(string_builder_cstr(builder), "Value: 42") == 0);
    
    string_builder_destroy(builder);
}

void test_string_builder_insert(void) {
    StringBuilder_t* builder = string_builder_create_default();
    string_builder_append_cstr(builder, "World!");
    string_builder_insert_cstr(builder, 0, "Hello, ");
    
    assert(strcmp(string_builder_cstr(builder), "Hello, World!") == 0);
    
    string_builder_destroy(builder);
}
```

### 9.2 性能测试

```c
void test_string_builder_performance(void) {
    const int ITERATIONS = 100000;
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < ITERATIONS; ++i) {
        StringBuilder_t* builder = string_builder_create(64);
        string_builder_append_cstr(builder, "Hello");
        string_builder_append_int(builder, i);
        String_t* str = string_builder_to_string(builder);
        string_destroy(str);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for %d operations\n", end - start, ITERATIONS);
}
```

### 9.3 边界测试

```c
void test_string_builder_edge_cases(void) {
    // 空字符串
    StringBuilder_t* builder = string_builder_create_default();
    assert(string_builder_is_empty(builder));
    
    // 插入空字符串
    string_builder_append_cstr(builder, "");
    assert(string_builder_is_empty(builder));
    
    // 超出范围的插入
    string_builder_append_cstr(builder, "Hello");
    string_builder_insert_cstr(builder, 100, "World!");
    assert(strcmp(string_builder_cstr(builder), "HelloWorld!") == 0);
    
    string_builder_destroy(builder);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 追加十六进制：`append_hex()`
- 追加Base64：`append_base64()`
- 追加URL编码：`append_url_encode()`
- 追加JSON转义：`append_json_escape()`
- 追加XML转义：`append_xml_escape()`

### 10.2 性能优化

- SIMD加速：使用SIMD指令进行字符串操作
- 内存池：频繁创建/销毁时使用内存池
- 预编译格式化字符串：优化重复的格式化操作
