# StringView 模块设计文档

## 1. 模块概述

**模块名称**：StringView  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/string_view.h`, `src/stdlib/src/string_view.c`  
**职责**：提供零拷贝的字符串视图实现

### 1.1 设计目标

- 零拷贝：不拥有内存，仅引用原始字符串
- 高性能：避免不必要的内存分配和拷贝
- 轻量级：简单、高效、易于使用
- 与String配合：完美配合String模块

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 视图创建 | 从String或C字符串创建视图 |
| 子串视图 | 高效的子串视图（零拷贝） |
| 字符串操作 | 比较、查找、分割（无修改） |
| 视图拼接 | 多个视图拼接为String |

## 2. 数据结构设计

### 2.1 StringView结构

```c
typedef struct StringView {
    const char* data;     // 指向原始字符串（不拥有内存）
    uint64_t length;      // 长度
} StringView_t;
```

### 2.2 StringView的内存布局

```
StringView_t
├── data (const char*) ────> "Hello, World!"
├── length (13)
└── (不拥有内存，仅引用)
```

## 3. 核心接口设计

### 3.1 创建视图

```c
// 从C字符串创建视图
StringView_t string_view_from_cstr(const char* cstr);

// 从C字符串和长度创建视图
StringView_t string_view_from_cstr_len(const char* cstr, uint64_t length);

// 从String创建完整视图
StringView_t string_view_from_string(const String_t* str);

// 从String创建子串视图
StringView_t string_view_from_string_range(const String_t* str, uint64_t start, uint64_t length);

// 创建空视图
StringView_t string_view_empty(void);
```

### 3.2 基本操作

```c
// 获取长度
uint64_t string_view_length(const StringView_t* view);

// 判断是否为空
bool string_view_is_empty(const StringView_t* view);

// 获取C字符串（可能需要临时拷贝以添加\0）
const char* string_view_cstr(const StringView_t* view, char* buffer, uint64_t buffer_size);

// 访问字符
char string_view_at(const StringView_t* view, uint64_t index);

// 查找前缀/后缀
bool string_view_starts_with(const StringView_t* view, const char* prefix);
bool string_view_ends_with(const StringView_t* view, const char* suffix);
```

### 3.3 比较操作

```c
// 比较两个视图
int string_view_compare(const StringView_t* v1, const StringView_t* v2);

// 判断相等
bool string_view_equals(const StringView_t* v1, const StringView_t* v2);

// 判断与C字符串相等
bool string_view_equals_cstr(const StringView_t* view, const char* cstr);

// 忽略大小写比较
int string_view_compare_ignore_case(const StringView_t* v1, const StringView_t* v2);
```

### 3.4 查找操作

```c
// 查找子串
int64_t string_view_find(const StringView_t* view, const char* substr);

// 从后往前查找
int64_t string_view_rfind(const StringView_t* view, const char* substr);

// 查找字符
int64_t string_view_find_char(const StringView_t* view, char c);

// 查找字符集（查找任意一个字符）
int64_t string_view_find_first_of(const StringView_t* view, const char* chars);

// 查找不在字符集中的字符
int64_t string_view_find_first_not_of(const StringView_t* view, const char* chars);

// 判断是否包含
bool string_view_contains(const StringView_t* view, const char* substr);
```

### 3.5 子串视图

```c
// 创建子串视图（零拷贝）
StringView_t string_view_substring(const StringView_t* view, uint64_t start, uint64_t length);

// 获取前缀视图
StringView_t string_view_prefix(const StringView_t* view, uint64_t length);

// 获取后缀视图
StringView_t string_view_suffix(const StringView_t* view, uint64_t length);

// 去除空白前缀
StringView_t string_view_trim_left(const StringView_t* view);

// 去除空白后缀
StringView_t string_view_trim_right(const StringView_t* view);

// 去除空白前后缀
StringView_t string_view_trim(const StringView_t* view);
```

### 3.6 分割操作

```c
// 分割字符串视图（返回分割后的视图数组）
typedef struct StringViewArray {
    StringView_t* views;
    uint64_t count;
} StringViewArray_t;

StringViewArray_t string_view_split(const StringView_t* view, const char* delimiter);

// 释放视图数组
void string_view_array_destroy(StringViewArray_t* array);
```

### 3.7 转换为String

```c
// 转换为String（拷贝）
String_t* string_view_to_string(const StringView_t* view);

// 追加到String
int string_view_append_to_string(const StringView_t* view, String_t* str);
```

## 4. 架构设计

### 4.1 StringView模块架构

```
┌─────────────────────────────────────────────────┐
│             StringView Module                   │
├─────────────────────────────────────────────────┤
│  View Creation                                 │
│  - string_view_from_cstr()                     │
│  - string_view_from_string()                   │
├─────────────────────────────────────────────────┤
│  View Operations (read-only)                   │
│  - compare, find, trim, split                  │
├─────────────────────────────────────────────────┤
│  String Conversion                             │
│  - string_view_to_string()                     │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
  String          char[]
  (owned)        (referenced)
```

### 4.2 零拷贝机制

```
Original String: "Hello, World!"
                   ↓
StringView:
├── data ──────────────> "Hello, World!"
└── length = 13

No memory copy occurred!
Only pointer and length stored.
```

## 5. 实现细节

### 5.1 比较操作

```c
int string_view_compare(const StringView_t* v1, const StringView_t* v2) {
    uint64_t min_len = v1->length < v2->length ? v1->length : v2->length;
    
    // 先比较共同长度
    int result = memcmp(v1->data, v2->data, min_len);
    if (result != 0) {
        return result;
    }
    
    // 长度短的更小
    if (v1->length < v2->length) {
        return -1;
    } else if (v1->length > v2->length) {
        return 1;
    }
    
    return 0;
}
```

### 5.2 查找操作

```c
int64_t string_view_find(const StringView_t* view, const char* substr) {
    uint64_t substr_len = strlen(substr);
    
    if (substr_len == 0) {
        return 0;
    }
    
    if (substr_len > view->length) {
        return -1;
    }
    
    // 使用标准库的strstr
    const char* found = strstr(view->data, substr);
    if (!found) {
        return -1;
    }
    
    return found - view->data;
}
```

### 5.3 分割操作

```c
StringViewArray_t string_view_split(const StringView_t* view, const char* delimiter) {
    StringViewArray_t result = {NULL, 0};
    
    uint64_t delimiter_len = strlen(delimiter);
    if (delimiter_len == 0) {
        return result;
    }
    
    // 估算最大分割数量
    uint64_t max_count = (view->length / delimiter_len) + 1;
    result.views = (StringView_t*)malloc(max_count * sizeof(StringView_t));
    if (!result.views) {
        return result;
    }
    
    const char* start = view->data;
    const char* end = view->data + view->length;
    const char* current = view->data;
    
    while (current <= end - delimiter_len) {
        if (memcmp(current, delimiter, delimiter_len) == 0) {
            // 添加分割视图
            result.views[result.count].data = start;
            result.views[result.count].length = current - start;
            result.count++;
            
            current += delimiter_len;
            start = current;
        } else {
            current++;
        }
    }
    
    // 添加最后一个视图
    if (start <= end) {
        result.views[result.count].data = start;
        result.views[result.count].length = end - start;
        result.count++;
    }
    
    return result;
}
```

### 5.4 去除空白

```c
StringView_t string_view_trim_left(const StringView_t* view) {
    StringView_t result = *view;
    
    const char* end = view->data + view->length;
    const char* current = view->data;
    
    while (current < end && isspace(*current)) {
        current++;
    }
    
    result.data = current;
    result.length = end - current;
    
    return result;
}

StringView_t string_view_trim_right(const StringView_t* view) {
    StringView_t result = *view;
    
    const char* start = view->data;
    const char* end = view->data + view->length;
    const char* current = end;
    
    while (current > start && isspace(*(current - 1))) {
        current--;
    }
    
    result.length = current - start;
    
    return result;
}

StringView_t string_view_trim(const StringView_t* view) {
    StringView_t temp = string_view_trim_left(view);
    return string_view_trim_right(&temp);
}
```

## 6. 使用示例

### 6.1 创建视图

```c
#include "string_view.h"

void create_view_example(void) {
    // 从C字符串创建
    StringView_t view1 = string_view_from_cstr("Hello, World!");
    printf("View length: %lu\n", string_view_length(&view1));
    
    // 从String创建
    String_t* str = string_from_cstr("Hello, World!");
    StringView_t view2 = string_view_from_string(str);
    printf("View length: %lu\n", string_view_length(&view2));
    
    string_destroy(str);
}
```

### 6.2 子串操作

```c
void substring_view_example(void) {
    StringView_t view = string_view_from_cstr("Hello, World!");
    
    // 零拷贝的子串视图
    StringView_t sub = string_view_substring(&view, 7, 5);  // "World"
    printf("Substring: %.*s\n", (int)string_view_length(&sub), sub.data);
    
    // 前缀视图
    StringView_t prefix = string_view_prefix(&view, 5);  // "Hello"
    printf("Prefix: %.*s\n", (int)string_view_length(&prefix), prefix.data);
    
    // 后缀视图
    StringView_t suffix = string_view_suffix(&view, 6);  // "World!"
    printf("Suffix: %.*s\n", (int)string_view_length(&suffix), suffix.data);
}
```

### 6.3 查找和比较

```c
void find_compare_example(void) {
    StringView_t view = string_view_from_cstr("Hello, World!");
    
    // 查找
    int64_t pos = string_view_find(&view, "World");
    printf("Found 'World' at position: %lld\n", (long long)pos);
    
    // 比较相等
    StringView_t target = string_view_from_cstr("Hello, World!");
    bool equal = string_view_equals(&view, &target);
    printf("Equal: %s\n", equal ? "true" : "false");
    
    // 前缀/后缀
    bool starts_hello = string_view_starts_with(&view, "Hello");
    bool ends_world = string_view_ends_with(&view, "World!");
    printf("Starts with 'Hello': %s\n", starts_hello ? "true" : "false");
    printf("Ends with 'World!': %s\n", ends_world ? "true" : "false");
}
```

### 6.4 分割字符串

```c
void split_example(void) {
    StringView_t view = string_view_from_cstr("apple,banana,cherry");
    
    // 分割字符串
    StringViewArray_t parts = string_view_split(&view, ",");
    
    printf("Split into %lu parts:\n", parts.count);
    for (uint64_t i = 0; i < parts.count; ++i) {
        printf("  Part %lu: %.*s\n", i, (int)string_view_length(&parts.views[i]), parts.views[i].data);
    }
    
    // 释放数组
    string_view_array_destroy(&parts);
}
```

### 6.5 去除空白

```c
void trim_example(void) {
    StringView_t view = string_view_from_cstr("  Hello, World!  ");
    
    // 去除前后空白
    StringView_t trimmed = string_view_trim(&view);
    printf("Trimmed: '%.*s'\n", (int)string_view_length(&trimmed), trimmed.data);
    
    // 只去除左边
    StringView_t left_trimmed = string_view_trim_left(&view);
    printf("Left trimmed: '%.*s'\n", (int)string_view_length(&left_trimmed), left_trimmed.data);
}
```

### 6.6 与String配合

```c
void string_view_to_string_example(void) {
    StringView_t view = string_view_from_cstr("Hello, World!");
    
    // 转换为String
    String_t* str = string_view_to_string(&view);
    printf("Converted: %s\n", string_cstr(str));
    
    // 追加到现有String
    String_t* builder = string_from_cstr("Prefix: ");
    string_view_append_to_string(&view, builder);
    printf("Appended: %s\n", string_cstr(builder));
    
    string_destroy(str);
    string_destroy(builder);
}
```

### 6.7 零拷贝性能对比

```c
void performance_comparison(void) {
    String_t* str = string_from_cstr("Hello, World!");
    
    uint64_t start = platform_get_current_time_us();
    
    // String方式（需要拷贝）
    for (int i = 0; i < 1000000; ++i) {
        String_t* sub = string_substring(str, 0, 5);
        string_destroy(sub);
    }
    uint64_t string_time = platform_get_current_time_us() - start;
    
    // StringView方式（零拷贝）
    start = platform_get_current_time_us();
    for (int i = 0; i < 1000000; ++i) {
        StringView_t view = string_view_from_string_range(str, 0, 5);
    }
    uint64_t view_time = platform_get_current_time_us() - start;
    
    printf("String substring time: %lu us\n", string_time);
    printf("StringView time: %lu us\n", view_time);
    printf("Speedup: %.2fx\n", (double)string_time / view_time);
    
    string_destroy(str);
}
```

## 7. 性能优化

### 7.1 零拷贝优势

- 无内存分配：StringView仅存储指针和长度
- 无数据拷贝：直接引用原始字符串
- 缓存友好：轻量级数据结构（16 bytes）

### 7.2 使用场景

| 场景 | 使用StringView | 使用String |
|------|----------------|-----------|
| 参数传递 | ✅ 推荐 | ⚠️ 需要拷贝 |
| 子串操作 | ✅ 零拷贝 | ❌ 需要拷贝 |
| 字符串修改 | ❌ 不可修改 | ✅ 可以修改 |
| 长期存储 | ❌ 原字符串可能失效 | ✅ 拥有内存 |
| 字典键 | ⚠️ 需要确保有效性 | ✅ 安全 |

### 7.3 性能考虑

- **StringView创建**：O(1)，仅设置指针和长度
- **StringView比较**：O(min(n, m))， memcmp比较
- **StringView查找**：O(n)，与String相同
- **StringView分割**：O(n)，需要分配视图数组

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 创建视图              │                    │
    │ StringView v1 = ...   │                    │
    │                      │                    │
    │ 读取 v1.data         │                    │
    │ 读取 v1.length       │                    │
    │                      │                    │
    │ (线程安全，只读)     │                    │
```

### 8.2 线程安全保证

- **StringView本身**：线程安全（只读数据结构）
- **原始字符串**：取决于原始字符串的线程安全性
- **注意事项**：
  - StringView引用的原始字符串必须在使用期间保持有效
  - 不要在多线程中共享StringView引用的同一个String

## 9. 测试策略

### 9.1 单元测试

```c
void test_string_view_basic(void) {
    StringView_t view = string_view_from_cstr("Hello");
    assert(string_view_length(&view) == 5);
    assert(string_view_equals_cstr(&view, "Hello"));
}

void test_string_view_substring(void) {
    StringView_t view = string_view_from_cstr("Hello, World!");
    StringView_t sub = string_view_substring(&view, 7, 5);
    assert(string_view_equals_cstr(&sub, "World"));
}

void test_string_view_compare(void) {
    StringView_t v1 = string_view_from_cstr("Hello");
    StringView_t v2 = string_view_from_cstr("Hello");
    assert(string_view_equals(&v1, &v2));
}

void test_string_view_split(void) {
    StringView_t view = string_view_from_cstr("a,b,c");
    StringViewArray_t parts = string_view_split(&view, ",");
    assert(parts.count == 3);
    assert(string_view_equals_cstr(&parts.views[0], "a"));
    assert(string_view_equals_cstr(&parts.views[1], "b"));
    assert(string_view_equals_cstr(&parts.views[2], "c"));
    string_view_array_destroy(&parts);
}
```

### 9.2 性能测试

```c
void test_string_view_performance(void) {
    String_t* str = string_from_cstr("Hello, World!");
    
    uint64_t start = platform_get_current_time_us();
    
    for (int i = 0; i < 1000000; ++i) {
        StringView_t view = string_view_from_string(str);
        StringView_t sub = string_view_substring(&view, 0, 5);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 1M operations\n", end - start);
    
    string_destroy(str);
}
```

### 9.3 边界测试

```c
void test_string_view_edge_cases(void) {
    // 空字符串
    StringView_t empty = string_view_from_cstr("");
    assert(string_view_is_empty(&empty));
    
    // 超出范围的子串
    StringView_t view = string_view_from_cstr("Hello");
    StringView_t sub = string_view_substring(&view, 0, 100);
    assert(string_view_equals_cstr(&sub, "Hello"));
    
    // 空分隔符分割
    StringViewArray_t empty_split = string_view_split(&view, "");
    assert(empty_split.count == 0);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 正则表达式匹配：`string_view_match_regex()`
- 大小写转换：`string_view_to_upper()`, `string_view_to_lower()`
- 字符串替换（返回新视图）：`string_view_replace()`
- 分割为String数组：避免手动转换

### 10.2 性能优化

- SIMD加速：使用SIMD指令进行字符串查找和比较
- 预编译正则表达式：提高正则匹配性能
- 内存池管理：频繁分割时使用内存池分配视图数组
