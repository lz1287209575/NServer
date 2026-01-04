# String 模块设计文档

## 1. 模块概述

**模块名称**：String  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/string.h`, `src/stdlib/src/string.c`  
**职责**：提供线程安全的动态字符串实现

### 1.1 设计目标

- 动态增长：自动扩容，无需手动管理内存
- 线程安全：支持多线程并发操作
- 高性能：优化的字符串操作
- 零拷贝：与其他模块配合（StringView）

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 字符串创建/销毁 | 内存管理自动化 |
| 字符串操作 | 拼接、比较、查找、替换 |
| 格式化 | 类似printf的格式化 |
| 线程安全 | 原子操作，无数据竞争 |
| 子串操作 | 高效的子串提取 |

## 2. 数据结构设计

### 2.1 String结构

```c
typedef struct String {
    char* data;           // 字符串数据
    uint64_t length;      // 当前长度
    uint64_t capacity;    // 容量（>= length + 1）
    Atomic_t ref_count;   // 引用计数（可选）
} String_t;
```

### 2.2 字符串视图

```c
typedef struct StringView {
    const char* data;     // 指向原始字符串（不拥有内存）
    uint64_t length;      // 长度
} StringView_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建空字符串
String_t* string_create(void);

// 从C字符串创建
String_t* string_from_cstr(const char* cstr);

// 从字节数组创建
String_t* string_from_bytes(const char* bytes, uint64_t length);

// 从格式化字符串创建
String_t* string_format(const char* format, ...);

// 复制字符串
String_t* string_copy(const String_t* str);

// 销毁字符串
void string_destroy(String_t* str);
```

### 3.2 基本操作

```c
// 获取长度
uint64_t string_length(const String_t* str);

// 获取C字符串（以\0结尾）
const char* string_cstr(const String_t* str);

// 判断是否为空
bool string_is_empty(const String_t* str);

// 比较字符串
int string_compare(const String_t* str1, const String_t* str2);

// 判断相等
bool string_equals(const String_t* str1, const String_t* str2);
```

### 3.3 修改操作

```c
// 追加C字符串
int string_append_cstr(String_t* str, const char* cstr);

// 追加字符串
int string_append_string(String_t* str, const String_t* other);

// 追加字符
int string_append_char(String_t* str, char c);

// 格式化追加
int string_append_format(String_t* str, const char* format, ...);

// 清空字符串
void string_clear(String_t* str);

// 截断字符串
int string_truncate(String_t* str, uint64_t new_length);
```

### 3.4 查找操作

```c
// 查找子串
int64_t string_find(const String_t* str, const char* substr);

// 从后往前查找
int64_t string_rfind(const String_t* str, const char* substr);

// 查找字符
int64_t string_find_char(const String_t* str, char c);

// 判断是否包含
bool string_contains(const String_t* str, const char* substr);
```

### 3.5 替换操作

```c
// 替换子串（第一次出现）
int string_replace_first(String_t* str, const char* old_str, const char* new_str);

// 替换所有子串
int string_replace_all(String_t* str, const char* old_str, const char* new_str);

// 移除子串
int string_remove(String_t* str, const char* substr);
```

### 3.6 子串操作

```c
// 提取子串
String_t* string_substring(const String_t* str, uint64_t start, uint64_t length);

// 创建字符串视图（零拷贝）
StringView_t string_view(const String_t* str, uint64_t start, uint64_t length);

// 创建完整视图
StringView_t string_view_full(const String_t* str);
```

### 3.7 线程安全操作

```c
// 原子追加（线程安全）
int string_append_atomic(String_t* str, const char* cstr);

// 原子赋值（线程安全）
int string_assign_atomic(String_t* str, const char* cstr);

// 引用计数（可选）
void string_ref(String_t* str);
void string_unref(String_t* str);
```

## 4. 架构设计

### 4.1 String模块架构

```
┌─────────────────────────────────────────────────┐
│              String Module                    │
├─────────────────────────────────────────────────┤
│  String Management                            │
│  - string_create()                           │
│  - string_destroy()                          │
├─────────────────────────────────────────────────┤
│  String Operations                            │
│  - append, compare, find, replace           │
├─────────────────────────────────────────────────┤
│  Thread-Safe Operations                      │
│  - atomic append/assign                       │
├─────────────────────────────────────────────────┤
│  String View (Zero-copy)                      │
│  - string_view()                             │
└─────────────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
MemoryAllocator   StringView
    │                │
    └────────────────┘
```

### 4.2 内存管理

```
String_t
├── data (char*) ──────> "Hello, World!"
├── length (11)
├── capacity (16)
└── ref_count (1)

Capacity增长策略：
- 初始：16 bytes
- 扩容：capacity * 2
- 最大：无限制
```

## 5. 实现细节

### 5.1 自动扩容

```c
static int ensure_capacity(String_t* str, uint64_t required) {
    if (str->capacity >= required + 1) {
        return 0;
    }
    
    uint64_t new_capacity = str->capacity * 2;
    if (new_capacity < required + 1) {
        new_capacity = required + 1;
    }
    
    char* new_data = realloc(str->data, new_capacity);
    if (!new_data) {
        return -1;
    }
    
    str->data = new_data;
    str->capacity = new_capacity;
    return 0;
}
```

### 5.2 线程安全操作

```c
int string_append_atomic(String_t* str, const char* cstr) {
    uint64_t cstr_len = strlen(cstr);
    uint64_t required = str->length + cstr_len;
    
    // 使用CAS操作确保扩容成功
    while (1) {
        uint64_t current_capacity = atomic_load(&str->capacity);
        if (current_capacity >= required + 1) {
            break;
        }
        
        uint64_t new_capacity = current_capacity * 2;
        if (new_capacity < required + 1) {
            new_capacity = required + 1;
        }
        
        if (atomic_compare_exchange_weak(&str->capacity,
                                         &current_capacity,
                                         new_capacity)) {
            // CAS成功，执行扩容
            char* new_data = realloc(str->data, new_capacity);
            if (!new_data) return -1;
            str->data = new_data;
            break;
        }
        // CAS失败，重试
    }
    
    // 追加数据
    memcpy(str->data + str->length, cstr, cstr_len);
    str->length = required;
    str->data[str->length] = '\0';
    
    return 0;
}
```

### 5.3 子串提取

```c
String_t* string_substring(const String_t* str, uint64_t start, uint64_t length) {
    if (start >= str->length) {
        return string_create();  // 返回空字符串
    }
    
    if (start + length > str->length) {
        length = str->length - start;
    }
    
    String_t* result = string_create();
    if (!result) return NULL;
    
    int ret = ensure_capacity(result, length);
    if (ret != 0) {
        string_destroy(result);
        return NULL;
    }
    
    memcpy(result->data, str->data + start, length);
    result->length = length;
    result->data[length] = '\0';
    
    return result;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "string.h"

int main(void) {
    // 创建字符串
    String_t* str1 = string_from_cstr("Hello");
    String_t* str2 = string_from_cstr(", World!");
    
    // 拼接字符串
    string_append_string(str1, str2);
    
    // 输出
    printf("Result: %s\n", string_cstr(str1));
    
    // 清理
    string_destroy(str1);
    string_destroy(str2);
    return 0;
}
```

### 6.2 格式化字符串

```c
void format_example(void) {
    String_t* str = string_create();
    
    // 追加格式化字符串
    string_append_format(str, "Player %s has %d HP", "Alice", 100);
    printf("%s\n", string_cstr(str));
    
    string_destroy(str);
}
```

### 6.3 查找和替换

```c
void find_replace_example(void) {
    String_t* str = string_from_cstr("Hello, World! World!");
    
    // 查找
    int64_t pos = string_find(str, "World");
    printf("Found 'World' at position: %lld\n", (long long)pos);
    
    // 替换所有
    string_replace_all(str, "World", "Universe");
    printf("After replace: %s\n", string_cstr(str));
    
    string_destroy(str);
}
```

### 6.4 子串操作

```c
void substring_example(void) {
    String_t* str = string_from_cstr("Hello, World!");
    
    // 提取子串
    String_t* sub = string_substring(str, 7, 5);  // "World"
    printf("Substring: %s\n", string_cstr(sub));
    
    // 创建字符串视图（零拷贝）
    StringView_t view = string_view(str, 0, 5);  // "Hello"
    printf("View: %.*s\n", (int)view.length, view.data);
    
    string_destroy(str);
    string_destroy(sub);
}
```

### 6.5 线程安全

```c
void* thread_worker(void* arg) {
    String_t* str = (String_t*)arg;
    
    // 原子追加（线程安全）
    for (int i = 0; i < 1000; ++i) {
        string_append_atomic(str, "x");
    }
    
    return NULL;
}

void thread_safe_example(void) {
    String_t* str = string_from_cstr("Initial: ");
    
    const int THREAD_COUNT = 10;
    Thread_t* threads[THREAD_COUNT];
    
    // 创建多个线程并发写字符串
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads[i] = thread_create(thread_worker, str);
    }
    
    // 等待所有线程完成
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(threads[i]);
    }
    
    printf("Final length: %lu\n", string_length(str));
    string_destroy(str);
}
```

## 7. 性能优化

### 7.1 内存优化

- 扩容策略：容量翻倍，减少realloc次数
- 内存对齐：优化缓存命中率
- 预分配：支持指定初始容量

### 7.2 字符串操作优化

- memmove vs memcpy：正确处理重叠区域
- 快速比较：先比较长度，再比较内容
- SIMD优化：使用SIMD指令进行字符串比较

### 7.3 零拷贝

- StringView：不拥有内存，仅引用
- 延迟拷贝：仅在需要时才拷贝数据
- 引用计数：避免不必要的拷贝

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
   │                      │                    │
   │ string_append()       │                    │
   │                      │                    │
   │ ────────────────>     │                    │
   │   CAS loop            │                    │
   │                      │                    │
   │   success             │                    │
   │                      │                    │
   │   append data         │                    │
   │                      │                    │
   │   update length       │                    │
   │                      │                    │
```

### 8.2 原子操作

- 使用CAS（Compare-And-Swap）确保线程安全
- 避免使用锁，提高性能
- 支持无锁并发读写

## 9. 测试策略

### 9.1 单元测试

```c
void test_string_basic(void) {
    String_t* str = string_from_cstr("Hello");
    assert(string_length(str) == 5);
    assert(string_equals_cstr(str, "Hello"));
    string_destroy(str);
}

void test_string_append(void) {
    String_t* str = string_from_cstr("Hello");
    string_append_cstr(str, ", World!");
    assert(string_equals_cstr(str, "Hello, World!"));
    string_destroy(str);
}

void test_string_find(void) {
    String_t* str = string_from_cstr("Hello, World!");
    int64_t pos = string_find(str, "World");
    assert(pos == 7);
    string_destroy(str);
}
```

### 9.2 性能测试

```c
void test_string_performance(void) {
    String_t* str = string_create();
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 1000000; ++i) {
        string_append_format(str, "%d", i);
        string_clear(str);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 1M operations\n", end - start);
    
    string_destroy(str);
}
```

### 9.3 并发测试

```c
void test_string_concurrent(void) {
    String_t* str = string_from_cstr("");
    
    const int THREAD_COUNT = 100;
    Thread_t* threads[THREAD_COUNT];
    
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads[i] = thread_create(concurrent_writer, str);
    }
    
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(threads[i]);
    }
    
    assert(string_length(str) == THREAD_COUNT * 1000);
    string_destroy(str);
}
```

## 10. 未来扩展

### 10.1 计划功能

- Unicode支持：UTF-8/UTF-16/UTF-32
- 正则表达式：正则匹配和替换
- 大小写转换：to_upper(), to_lower()
- 去除空白：trim(), ltrim(), rtrim()
- 分割字符串：split()

### 10.2 性能优化

- 字符串常量池
- 短字符串优化（SSO）
- 内存池分配
- SIMD加速字符串操作
