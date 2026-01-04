# StringBuffer 模块设计文档

## 1. 模块概述

**模块名称**：StringBuffer
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/string_buffer.h`, `src/stdlib/src/string_buffer.c`
**职责**：提供高效的字符串缓冲区，支持动态增长和格式化操作

### 1.1 设计目标

- 高效拼接：高效的字符串拼接操作
- 动态增长：自动扩容缓冲区
- 格式化：支持printf风格格式化
- 零拷贝：减少内存拷贝操作
- 线程安全：可选的线程安全支持

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 缓冲区管理 | 创建/销毁/重置/清空 |
| 字符串追加 | 追加字符串/字符/字节数组 |
| 格式化 | printf风格格式化 |
| 查询 | 获取长度/容量/数据 |
| 转换 | 转换为String/StringView/C字符串 |

## 2. 数据结构设计

### 2.1 字符串缓冲区

```c
typedef struct StringBuffer {
    char* buffer;              // 缓冲区
    size_t length;            // 当前长度
    size_t capacity;          // 容量
    size_t initial_capacity;  // 初始容量

    // 扩容策略
    size_t growth_factor;      // 扩容因子（通常为2）
    size_t max_capacity;      // 最大容量

    // 线程安全
    Mutex_t* mutex;           // 互斥锁
    bool thread_safe;         // 是否线程安全
} StringBuffer_t;
```

### 2.2 StringBuffer视图

```c
typedef struct StringBufferView {
    const char* buffer;      // 缓冲区指针
    size_t length;            // 长度
} StringBufferView_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建字符串缓冲区
StringBuffer_t* string_buffer_create(void);

// 创建字符串缓冲区（指定初始容量）
StringBuffer_t* string_buffer_create_with_capacity(size_t initial_capacity);

// 创建字符串缓冲区（指定配置）
typedef struct StringBufferConfig {
    size_t initial_capacity;  // 初始容量
    size_t growth_factor;     // 扩容因子
    size_t max_capacity;      // 最大容量
    bool thread_safe;         // 是否线程安全
} StringBufferConfig_t;

StringBuffer_t* string_buffer_create_with_config(
    const StringBufferConfig_t* config);

// 销毁字符串缓冲区
void string_buffer_destroy(StringBuffer_t* sb);
```

### 3.2 缓冲区管理

```c
// 重置缓冲区（保留容量，清空内容）
void string_buffer_reset(StringBuffer_t* sb);

// 清空缓冲区（释放内存，容量重置为初始值）
void string_buffer_clear(StringBuffer_t* sb);

// 缩容缓冲区到实际大小
int string_buffer_shrink_to_fit(StringBuffer_t* sb);

// 预分配容量
int string_buffer_reserve(StringBuffer_t* sb, size_t capacity);
```

### 3.3 字符串追加

```c
// 追加字符串
int string_buffer_append(StringBuffer_t* sb, const char* str);

// 追加字符串（指定长度）
int string_buffer_append_n(StringBuffer_t* sb, const char* str, size_t len);

// 追加字符
int string_buffer_append_char(StringBuffer_t* sb, char c);

// 追加字节数组
int string_buffer_append_bytes(StringBuffer_t* sb, const void* data, size_t len);

// 追加String
int string_buffer_append_string(StringBuffer_t* sb, const String_t* str);

// 追加StringView
int string_buffer_append_string_view(StringBuffer_t* sb, const StringView_t* sv);
```

### 3.4 格式化

```c
// 格式化追加（printf风格）
int string_buffer_append_printf(StringBuffer_t* sb, const char* format, ...);

// 格式化追加（va_list）
int string_buffer_append_vprintf(StringBuffer_t* sb, const char* format, va_list args);

// 格式化（重置后格式化）
int string_buffer_printf(StringBuffer_t* sb, const char* format, ...);
```

### 3.5 查询接口

```c
// 获取缓冲区长度
size_t string_buffer_length(const StringBuffer_t* sb);

// 获取缓冲区容量
size_t string_buffer_capacity(const StringBuffer_t* sb);

// 获取缓冲区数据
const char* string_buffer_data(const StringBuffer_t* sb);

// 获取缓冲区C字符串（以\0结尾）
const char* string_buffer_c_str(StringBuffer_t* sb);

// 获取StringBufferView
StringBufferView_t string_buffer_view(const StringBuffer_t* sb);

// 检查是否为空
bool string_buffer_is_empty(const StringBuffer_t* sb);
```

### 3.6 转换接口

```c
// 转换为String（复制）
String_t* string_buffer_to_string(const StringBuffer_t* sb);

// 转换为StringView（零拷贝）
StringView_t string_buffer_to_string_view(const StringBuffer_t* sb);

// 复制到缓冲区
size_t string_buffer_copy(const StringBuffer_t* sb, char* dest, size_t dest_size);
```

### 3.7 比较接口

```c
// 比较两个StringBuffer
int string_buffer_compare(const StringBuffer_t* sb1, const StringBuffer_t* sb2);

// 比较StringBuffer和C字符串
int string_buffer_compare_c_str(const StringBuffer_t* sb, const char* str);

// 检查相等
bool string_buffer_equals(const StringBuffer_t* sb1, const StringBuffer_t* sb2);

// 检查是否包含
bool string_buffer_contains(const StringBuffer_t* sb, const char* substr);
```

### 3.8 线程安全

```c
// 设置线程安全
void string_buffer_set_thread_safe(StringBuffer_t* sb, bool safe);

// 获取线程安全状态
bool string_buffer_is_thread_safe(const StringBuffer_t* sb);

// 加锁（手动控制）
void string_buffer_lock(StringBuffer_t* sb);

// 解锁
void string_buffer_unlock(StringBuffer_t* sb);
```

## 4. 架构设计

### 4.1 StringBuffer模块架构

```
┌─────────────────────────────────────────┐
│         StringBuffer Module              │
├─────────────────────────────────────────┤
│  Buffer Management                        │
│  - create/destroy                       │
│  - reset/clear/shrink                   │
│  - reserve                              │
├─────────────────────────────────────────┤
│  String Operations                        │
│  - append (str/char/bytes）             │
│  - append_printf                        │
├─────────────────────────────────────────┤
│  Query Operations                        │
│  - length/capacity/data                  │
│  - is_empty                             │
├─────────────────────────────────────────┤
│  Conversion                              │
│  - to_string/to_string_view             │
│  - copy                                 │
├─────────────────────────────────────────┤
│  Comparison                              │
│  - compare/equals/contains              │
├─────────────────────────────────────────┤
│  Thread-Safety                          │
│  - lock/unlock                          │
└─────────────────────────────────────────┘
```

### 4.2 缓冲区增长策略

```
Initial Buffer
┌──────────────┐
│   [Free]     │  Capacity: 16
└──────────────┘

After Append "Hello"
┌─────┬────────┐
│Hello│  Free  │  Length: 5
└─────┴────────┘

After Append ", World!" (Need 8 more, capacity 16-5=11 OK)
┌─────────┬───┐
│Hello, World!││  Length: 13
└─────────┴───┘

After Append " Extended" (Need 9 more, capacity 16-13=3 < 9)
    ↓
Reallocate (16 * 2 = 32)
┌────────────────────┬──────┐
│Hello, World! Extended│ Free │  Length: 22
└────────────────────┴──────┘
```

### 4.3 格式化流程

```
string_buffer_append_printf(sb, "Hello %s, count=%d", name, count)
        │
        ├─> va_start
        │
        ├─> Calculate needed size (vsnprintf(NULL, 0, ...))
        │
        ├─> Check capacity
        │     ├─> Sufficient? ──Yes──> continue
        │     └─> No ──> Reallocate
        │
        ├─> Format to buffer (vsnprintf)
        │
        └─> Update length
```

## 5. 实现细节

### 5.1 创建缓冲区

```c
StringBuffer_t* string_buffer_create(void) {
    StringBufferConfig_t config;
    config.initial_capacity = 64;    // 默认初始容量64字节
    config.growth_factor = 2;       // 扩容因子2
    config.max_capacity = SIZE_MAX;  // 无最大容量限制
    config.thread_safe = false;     // 默认非线程安全

    return string_buffer_create_with_config(&config);
}

StringBuffer_t* string_buffer_create_with_config(
    const StringBufferConfig_t* config) {

    StringBuffer_t* sb = malloc(sizeof(StringBuffer_t));
    if (!sb) return NULL;

    memset(sb, 0, sizeof(StringBuffer_t));

    // 分配缓冲区
    sb->buffer = malloc(config->initial_capacity);
    if (!sb->buffer) {
        free(sb);
        return NULL;
    }

    sb->buffer[0] = '\0';
    sb->length = 0;
    sb->capacity = config->initial_capacity;
    sb->initial_capacity = config->initial_capacity;
    sb->growth_factor = config->growth_factor;
    sb->max_capacity = config->max_capacity;
    sb->thread_safe = config->thread_safe;

    // 创建互斥锁（如果需要）
    if (sb->thread_safe) {
        sb->mutex = mutex_create();
        if (!sb->mutex) {
            free(sb->buffer);
            free(sb);
            return NULL;
        }
    } else {
        sb->mutex = NULL;
    }

    return sb;
}
```

### 5.2 扩容缓冲区

```c
static int ensure_capacity(StringBuffer_t* sb, size_t required) {
    if (sb->capacity >= required) return 0;

    // 检查最大容量
    if (required > sb->max_capacity) {
        return -1;
    }

    // 计算新容量
    size_t new_capacity = sb->capacity;
    while (new_capacity < required && new_capacity < sb->max_capacity) {
        new_capacity *= sb->growth_factor;
    }

    // 检查是否超过最大容量
    if (new_capacity > sb->max_capacity) {
        new_capacity = sb->max_capacity;
    }

    // 重新分配
    char* new_buffer = realloc(sb->buffer, new_capacity);
    if (!new_buffer) {
        return -1;
    }

    sb->buffer = new_buffer;
    sb->capacity = new_capacity;

    return 0;
}
```

### 5.3 追加字符串

```c
int string_buffer_append(StringBuffer_t* sb, const char* str) {
    if (!sb || !str) return -1;

    size_t len = strlen(str);

    if (sb->thread_safe) {
        mutex_lock(sb->mutex);
    }

    // 确保容量足够
    if (ensure_capacity(sb, sb->length + len + 1) != 0) {
        if (sb->thread_safe) {
            mutex_unlock(sb->mutex);
        }
        return -1;
    }

    // 追加字符串
    memcpy(sb->buffer + sb->length, str, len + 1);  // +1 for \0
    sb->length += len;

    if (sb->thread_safe) {
        mutex_unlock(sb->mutex);
    }

    return 0;
}

int string_buffer_append_n(StringBuffer_t* sb, const char* str, size_t len) {
    if (!sb || !str) return -1;

    if (sb->thread_safe) {
        mutex_lock(sb->mutex);
    }

    // 确保容量足够
    if (ensure_capacity(sb, sb->length + len + 1) != 0) {
        if (sb->thread_safe) {
            mutex_unlock(sb->mutex);
        }
        return -1;
    }

    // 追加字符串
    memcpy(sb->buffer + sb->length, str, len);
    sb->buffer[sb->length + len] = '\0';
    sb->length += len;

    if (sb->thread_safe) {
        mutex_unlock(sb->mutex);
    }

    return 0;
}
```

### 5.4 格式化追加

```c
int string_buffer_append_printf(StringBuffer_t* sb, const char* format, ...) {
    if (!sb || !format) return -1;

    va_list args;
    va_start(args, format);

    int ret = string_buffer_append_vprintf(sb, format, args);

    va_end(args);

    return ret;
}

int string_buffer_append_vprintf(StringBuffer_t* sb, const char* format, va_list args) {
    if (!sb || !format) return -1;

    if (sb->thread_safe) {
        mutex_lock(sb->mutex);
    }

    // 计算所需空间
    va_list args_copy;
    va_copy(args_copy, args);
    int needed = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);

    if (needed < 0) {
        if (sb->thread_safe) {
            mutex_unlock(sb->mutex);
        }
        return -1;
    }

    size_t needed_size = (size_t)needed + 1;  // +1 for \0

    // 确保容量足够
    if (ensure_capacity(sb, sb->length + needed_size) != 0) {
        if (sb->thread_safe) {
            mutex_unlock(sb->mutex);
        }
        return -1;
    }

    // 格式化到缓冲区
    int written = vsnprintf(sb->buffer + sb->length, needed_size, format, args);
    if (written < 0) {
        if (sb->thread_safe) {
            mutex_unlock(sb->mutex);
        }
        return -1;
    }

    sb->length += (size_t)written;

    if (sb->thread_safe) {
        mutex_unlock(sb->mutex);
    }

    return 0;
}
```

### 5.5 转换为String

```c
String_t* string_buffer_to_string(const StringBuffer_t* sb) {
    if (!sb) return NULL;

    // 创建String（复制数据）
    return string_create_n(sb->buffer, sb->length);
}

StringView_t string_buffer_to_string_view(const StringBuffer_t* sb) {
    StringView_t sv;
    sv.data = sb->buffer;
    sv.length = sb->length;
    return sv;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "string_buffer.h"

int main(void) {
    // 创建字符串缓冲区
    StringBuffer_t* sb = string_buffer_create();

    // 追加字符串
    string_buffer_append(sb, "Hello");
    string_buffer_append(sb, ", ");
    string_buffer_append(sb, "World!");

    printf("Buffer: %s\n", string_buffer_data(sb));  // "Hello, World!"
    printf("Length: %zu\n", string_buffer_length(sb));  // 13

    // 销毁缓冲区
    string_buffer_destroy(sb);

    return 0;
}
```

### 6.2 格式化

```c
int main(void) {
    StringBuffer_t* sb = string_buffer_create();

    // 格式化追加
    string_buffer_append_printf(sb, "Name: %s\n", "Alice");
    string_buffer_append_printf(sb, "Age: %d\n", 30);
    string_buffer_append_printf(sb, "Score: %.2f\n", 95.5);

    printf("Formatted:\n%s", string_buffer_data(sb));

    // 重置并格式化
    string_buffer_reset(sb);
    string_buffer_printf(sb, "User: %s, ID: %lu", "Bob", 12345);

    printf("Reset and reformatted: %s\n", string_buffer_data(sb));

    string_buffer_destroy(sb);

    return 0;
}
```

### 6.3 扩容测试

```c
int main(void) {
    // 创建小初始容量的缓冲区
    StringBufferConfig_t config;
    config.initial_capacity = 16;
    config.growth_factor = 2;
    config.max_capacity = 1024;
    config.thread_safe = false;

    StringBuffer_t* sb = string_buffer_create_with_config(&config);

    printf("Initial capacity: %zu\n", string_buffer_capacity(sb));  // 16

    // 追加长字符串（触发扩容）
    string_buffer_append(sb, "This is a long string that will cause reallocation");

    printf("After append capacity: %zu\n", string_buffer_capacity(sb));  // 64
    printf("Length: %zu\n", string_buffer_length(sb));  // 51

    string_buffer_destroy(sb);

    return 0;
}
```

### 6.4 线程安全

```c
#include "thread.h"

void* append_worker(void* arg) {
    StringBuffer_t* sb = (StringBuffer_t*)arg;

    for (int i = 0; i < 1000; i++) {
        string_buffer_append_printf(sb, "%d ", i);
    }

    return NULL;
}

int main(void) {
    // 创建线程安全的缓冲区
    StringBufferConfig_t config;
    config.initial_capacity = 1024;
    config.growth_factor = 2;
    config.max_capacity = SIZE_MAX;
    config.thread_safe = true;

    StringBuffer_t* sb = string_buffer_create_with_config(&config);

    // 创建多个线程并发追加
    Thread_t threads[4];
    for (int i = 0; i < 4; i++) {
        thread_create(&threads[i], append_worker, sb);
    }

    // 等待线程完成
    for (int i = 0; i < 4; i++) {
        thread_join(&threads[i]);
    }

    printf("Final length: %zu\n", string_buffer_length(sb));

    string_buffer_destroy(sb);

    return 0;
}
```

### 6.5 转换和比较

```c
int main(void) {
    StringBuffer_t* sb1 = string_buffer_create();
    StringBuffer_t* sb2 = string_buffer_create();

    // 追加相同内容
    string_buffer_append(sb1, "Hello");
    string_buffer_append(sb2, "Hello");

    // 比较相等
    bool equal = string_buffer_equals(sb1, sb2);
    printf("Equal: %s\n", equal ? "true" : "false");  // true

    // 转换为String
    String_t* str = string_buffer_to_string(sb1);
    printf("String: %s\n", string_data(str));

    string_destroy(str);

    // 转换为StringView（零拷贝）
    StringView_t sv = string_buffer_to_string_view(sb2);
    printf("StringView: %.*s\n", (int)sv.length, sv.data);

    string_buffer_destroy(sb1);
    string_buffer_destroy(sb2);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 扩容策略：指数增长减少分配次数
- 预分配：reserve预分配足够空间
- 内存对齐：优化缓存命中率
- 零拷贝：StringView零拷贝访问

### 7.2 性能考虑

- 追加操作：平均O(1)，最坏O(n)（扩容时）
- 格式化：O(n)（n为结果长度）
- 内存使用：容量通常为长度的1-2倍
- 扩容因子：通常为2（平衡分配次数和内存使用）

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个缓冲区一个锁
- 可选配置：用户可选择是否线程安全
- 手动锁控制：支持手动加锁/解锁

## 9. 测试策略

### 9.1 单元测试

```c
void test_string_buffer_basic(void) {
    StringBuffer_t* sb = string_buffer_create();

    // 测试追加
    string_buffer_append(sb, "Hello");
    assert(string_buffer_length(sb) == 5);
    assert(strcmp(string_buffer_data(sb), "Hello") == 0);

    // 测试扩容
    string_buffer_append(sb, ", World!");
    assert(string_buffer_length(sb) == 13);

    // 测试重置
    string_buffer_reset(sb);
    assert(string_buffer_length(sb) == 0);
    assert(string_buffer_is_empty(sb));

    string_buffer_destroy(sb);
}
```

### 9.2 性能测试

```c
void test_string_buffer_performance(void) {
    StringBuffer_t* sb = string_buffer_create();

    uint64_t start = platform_get_current_time_us();

    // 追加10000次
    for (int i = 0; i < 10000; i++) {
        string_buffer_append(sb, "test ");
    }

    uint64_t elapsed = platform_get_current_time_us() - start;

    printf("Appended 10000 times in %lu us (%.0f ops/sec)\n",
           elapsed, 10000.0 / (elapsed / 1000000.0));

    string_buffer_destroy(sb);
}
```

### 9.3 并发测试

```c
void test_string_buffer_concurrent(void) {
    StringBufferConfig_t config;
    config.thread_safe = true;
    StringBuffer_t* sb = string_buffer_create_with_config(&config);

    const int THREAD_COUNT = 10;

    // 创建多个线程并发追加
    Thread_t threads[THREAD_COUNT];
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_create(&threads[i], append_worker, sb);
    }

    // 等待完成
    for (int i = 0; i < THREAD_COUNT; i++) {
        thread_join(&threads[i]);
    }

    // 验证长度
    assert(string_buffer_length(sb) == THREAD_COUNT * 1000);

    string_buffer_destroy(sb);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 预分配策略：多种扩容策略选择
- 内存池：与MemoryPool集成
- 性能监控：内存分配/拷贝统计
- 自定义分配器：支持自定义内存分配器

### 10.2 性能优化

- SBO（Small Buffer Optimization）：小缓冲区优化
- 链式缓冲区：超大字符串支持
- 无锁实现：原子操作实现无锁缓冲区
- SIMD优化：批量字符操作优化
