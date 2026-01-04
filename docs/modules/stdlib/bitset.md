# BitSet 模块设计文档

## 1. 模块概述

**模块名称**：BitSet  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/bitset.h`, `src/stdlib/src/bitset.c`  
**职责**：提供位集合实现

### 1.1 设计目标

- 高效存储：压缩布尔值存储
- 位操作：高效的位运算
- 动态扩容：自动管理容量
- 泛型支持：通过位索引访问

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 设置/清除位 | 设置或清除指定位 |
| 测试位 | 检查指定位是否被设置 |
| 位运算 | 与、或、异或、非 |
| 批量操作 | 设置/清除范围、统计置位数 |
| 序列化 | 与字节数组互转 |

## 2. 数据结构设计

### 2.1 BitSet结构

```c
typedef struct BitSet {
    uint64_t* bits;       // 位数据（每个元素64位）
    uint64_t size;        // 位数量
    uint64_t capacity;    // 容量（位数）
} BitSet_t;
```

### 2.2 BitSet的内存布局

```
BitSet_t
├── bits ──────> [uint64_t][uint64_t][uint64_t][...]
├── size (20 bits)
├── capacity (64 bits)
└── (使用每个uint64_t存储64位)

Bit mapping:
Bit 0-63    -> bits[0]
Bit 64-127  -> bits[1]
Bit 128-191 -> bits[2]
...
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建BitSet
BitSet_t* bitset_create(uint64_t initial_size);

// 从字节数组创建BitSet
BitSet_t* bitset_from_bytes(const uint8_t* bytes, uint64_t byte_count);

// 从整数创建BitSet（每位代表一个标志）
BitSet_t* bitset_from_uint64(uint64_t value);

// 销毁BitSet
void bitset_destroy(BitSet_t* bitset);
```

### 3.2 基本操作

```c
// 获取位数量
uint64_t bitset_size(const BitSet_t* bitset);

// 获取容量
uint64_t bitset_capacity(const BitSet_t* bitset);

// 判断是否为空
bool bitset_is_empty(const BitSet_t* bitset);

// 清空所有位
void bitset_clear(BitSet_t* bitset);

// 设置所有位
void bitset_set_all(BitSet_t* bitset);

// 翻转所有位
void bitset_flip(BitSet_t* bitset);

// 扩展容量
int bitset_resize(BitSet_t* bitset, uint64_t new_size);
```

### 3.3 位操作

```c
// 设置位
void bitset_set(BitSet_t* bitset, uint64_t index);

// 清除位
void bitset_clear_bit(BitSet_t* bitset, uint64_t index);

// 翻转位
void bitset_flip_bit(BitSet_t* bitset, uint64_t index);

// 测试位（返回位值）
bool bitset_test(const BitSet_t* bitset, uint64_t index);

// 设置位为指定值
void bitset_assign(BitSet_t* bitset, uint64_t index, bool value);
```

### 3.4 批量操作

```c
// 设置范围
void bitset_set_range(BitSet_t* bitset, uint64_t start, uint64_t length);

// 清除范围
void bitset_clear_range(BitSet_t* bitset, uint64_t start, uint64_t length);

// 翻转范围
void bitset_flip_range(BitSet_t* bitset, uint64_t start, uint64_t length);

// 统计置位数
uint64_t bitset_count(const BitSet_t* bitset);

// 查找第一个置位的索引
int64_t bitset_find_first(const BitSet_t* bitset);

// 查找下一个置位的索引
int64_t bitset_find_next(const BitSet_t* bitset, uint64_t start);

// 查找第一个零位的索引
int64_t bitset_find_first_zero(const BitSet_t* bitset);
```

### 3.5 位运算

```c
// 位与（bitset = bitset & other）
void bitset_and(BitSet_t* bitset, const BitSet_t* other);

// 位或（bitset = bitset | other）
void bitset_or(BitSet_t* bitset, const BitSet_t* other);

// 位异或（bitset = bitset ^ other）
void bitset_xor(BitSet_t* bitset, const BitSet_t* other);

// 位非（bitset = ~bitset）
void bitset_not(BitSet_t* bitset);

// 差集（bitset = bitset & ~other）
void bitset_and_not(BitSet_t* bitset, const BitSet_t* other);
```

### 3.6 比较操作

```c
// 判断相等
bool bitset_equals(const BitSet_t* a, const BitSet_t* b);

// 判断是否为子集（a是b的子集）
bool bitset_is_subset(const BitSet_t* a, const BitSet_t* b);

// 判断是否为超集（a是b的超集）
bool bitset_is_superset(const BitSet_t* a, const BitSet_t* b);

// 判断是否不相交（a和b没有公共置位）
bool bitset_is_disjoint(const BitSet_t* a, const BitSet_t* b);

// 比较位字典序
int bitset_compare(const BitSet_t* a, const BitSet_t* b);
```

### 3.7 序列化

```c
// 转换为字节数组
uint8_t* bitset_to_bytes(const BitSet_t* bitset, uint64_t* out_byte_count);

// 转换为uint64_t（如果size <= 64）
uint64_t bitset_to_uint64(const BitSet_t* bitset);

// 转换为字符串（二进制表示）
String_t* bitset_to_string(const BitSet_t* bitset);

// 从字符串加载（二进制表示）
BitSet_t* bitset_from_string(const char* str);
```

### 3.8 迭代器

```c
// 迭代器结构
typedef struct BitSetIterator {
    const BitSet_t* bitset;
    uint64_t current;
    uint64_t size;
} BitSetIterator_t;

// 创建迭代器
BitSetIterator_t bitset_iterator(const BitSet_t* bitset);

// 判断是否有下一个
bool bitset_iterator_has_next(const BitSetIterator_t* it);

// 获取下一个置位的索引
uint64_t bitset_iterator_next(BitSetIterator_t* it);
```

## 4. 架构设计

### 4.1 BitSet模块架构

```
┌─────────────────────────────────────────────────┐
│             BitSet Module                      │
├─────────────────────────────────────────────────┤
│  Set Creation/Destroy                          │
│  - bitset_create()                             │
│  - bitset_destroy()                            │
├─────────────────────────────────────────────────┤
│  Bit Operations                                │
│  - set(), clear_bit(), flip_bit(), test()       │
├─────────────────────────────────────────────────┤
│  Batch Operations                              │
│  - set_range(), count(), find_first()           │
├─────────────────────────────────────────────────┤
│  Bitwise Operations                            │
│  - and(), or(), xor(), not()                   │
├─────────────────────────────────────────────────┤
│  Serialization                                 │
│  - to_bytes(), to_uint64(), to_string()        │
└─────────────────────────────────────────────────┘
             ↓
    ┌────────┴────────┐
    │                 │
MemoryAllocator   uint64_t[]
  (allocation)    (bits)
```

### 4.2 位索引映射

```
Bit index: 0  1  2  3  4  5  6  7  8  9 10 ...
Byte:       [0         ][1         ][2         ]
Word index: [          0           ][          1           ]
Bit in word: [0][1][2][3][4][5][6][7][8][9][10]...

word_index = bit_index / 64
bit_in_word = bit_index % 64
```

## 5. 实现细节

### 5.1 计算word索引和偏移

```c
#define WORD_INDEX(bit) ((bit) / 64)
#define BIT_IN_WORD(bit) ((bit) % 64)
#define BIT_MASK(bit) (1ULL << BIT_IN_WORD(bit))
```

### 5.2 设置位

```c
void bitset_set(BitSet_t* bitset, uint64_t index) {
    if (index >= bitset->capacity) {
        // 扩容
        uint64_t new_capacity = bitset->capacity * 2;
        if (new_capacity <= index) {
            new_capacity = index + 64;
        }
        
        uint64_t* new_bits = realloc(bitset->bits, (new_capacity / 64 + 1) * sizeof(uint64_t));
        if (!new_bits) {
            return;
        }
        
        // 初始化新增的位
        uint64_t old_words = (bitset->capacity / 64 + 1);
        uint64_t new_words = (new_capacity / 64 + 1);
        memset(new_bits + old_words, 0, (new_words - old_words) * sizeof(uint64_t));
        
        bitset->bits = new_bits;
        bitset->capacity = new_capacity;
    }
    
    bitset->bits[WORD_INDEX(index)] |= BIT_MASK(index);
    if (index >= bitset->size) {
        bitset->size = index + 1;
    }
}
```

### 5.3 测试位

```c
bool bitset_test(const BitSet_t* bitset, uint64_t index) {
    if (index >= bitset->size) {
        return false;
    }
    
    return (bitset->bits[WORD_INDEX(index)] & BIT_MASK(index)) != 0;
}
```

### 5.4 位与

```c
void bitset_and(BitSet_t* bitset, const BitSet_t* other) {
    uint64_t min_words = bitset->size < other->size ? 
                        bitset->size / 64 + 1 : 
                        other->size / 64 + 1;
    
    for (uint64_t i = 0; i < min_words; ++i) {
        bitset->bits[i] &= other->bits[i];
    }
    
    // 清除超出min_words的位
    for (uint64_t i = min_words; i <= bitset->size / 64; ++i) {
        bitset->bits[i] = 0;
    }
}
```

### 5.5 统计置位数

```c
uint64_t bitset_count(const BitSet_t* bitset) {
    uint64_t count = 0;
    uint64_t word_count = bitset->size / 64 + 1;
    
    for (uint64_t i = 0; i < word_count; ++i) {
        // 使用编译器内置函数统计置位数
        count += __builtin_popcountll(bitset->bits[i]);
    }
    
    return count;
}
```

### 5.6 查找第一个置位

```c
int64_t bitset_find_first(const BitSet_t* bitset) {
    uint64_t word_count = bitset->size / 64 + 1;
    
    for (uint64_t i = 0; i < word_count; ++i) {
        if (bitset->bits[i] != 0) {
            // 找到第一个非零的word
            uint64_t bit_in_word = __builtin_ctzll(bitset->bits[i]);
            return i * 64 + bit_in_word;
        }
    }
    
    return -1;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "bitset.h"

void basic_usage_example(void) {
    // 创建BitSet
    BitSet_t* bitset = bitset_create(100);
    
    // 设置位
    bitset_set(bitset, 10);
    bitset_set(bitset, 20);
    bitset_set(bitset, 30);
    
    // 测试位
    bool is_set = bitset_test(bitset, 20);
    printf("Bit 20 is set: %s\n", is_set ? "true" : "false");
    
    // 清除位
    bitset_clear_bit(bitset, 20);
    is_set = bitset_test(bitset, 20);
    printf("Bit 20 is set: %s\n", is_set ? "true" : "false");
    
    // 统计置位数
    uint64_t count = bitset_count(bitset);
    printf("Set bits: %lu\n", count);
    
    // 销毁
    bitset_destroy(bitset);
}
```

### 6.2 批量操作

```c
void batch_operations_example(void) {
    BitSet_t* bitset = bitset_create(100);
    
    // 设置范围
    bitset_set_range(bitset, 10, 20);  // 设置10-29
    
    // 统计置位数
    uint64_t count = bitset_count(bitset);
    printf("Set bits: %lu\n", count);  // 应该是20
    
    // 查找第一个置位
    int64_t first = bitset_find_first(bitset);
    printf("First set bit: %lld\n", (long long)first);  // 应该是10
    
    // 查找下一个置位
    int64_t next = bitset_find_next(bitset, 15);
    printf("Next set bit after 15: %lld\n", (long long)next);  // 应该是16
    
    // 清除范围
    bitset_clear_range(bitset, 10, 10);  // 清除10-19
    count = bitset_count(bitset);
    printf("Set bits: %lu\n", count);  // 应该是10
    
    bitset_destroy(bitset);
}
```

### 6.3 位运算

```c
void bitwise_operations_example(void) {
    BitSet_t* a = bitset_create(100);
    BitSet_t* b = bitset_create(100);
    
    // 设置位
    bitset_set(a, 10);
    bitset_set(a, 20);
    bitset_set(a, 30);
    
    bitset_set(b, 20);
    bitset_set(b, 30);
    bitset_set(b, 40);
    
    // 位与
    bitset_and(a, b);
    printf("AND result count: %lu\n", bitset_count(a));  // 应该是2（20, 30）
    
    // 位或
    bitset_or(a, b);
    printf("OR result count: %lu\n", bitset_count(a));  // 应该是3（20, 30, 40）
    
    // 位异或
    bitset_xor(a, b);
    printf("XOR result count: %lu\n", bitset_count(a));  // 应该是1（40）
    
    bitset_destroy(a);
    bitset_destroy(b);
}
```

### 6.4 权限系统

```c
void permission_system_example(void) {
    // 定义权限位
    enum Permission {
        PERM_READ   = 0,
        PERM_WRITE  = 1,
        PERM_DELETE = 2,
        PERM_ADMIN  = 3
    };
    
    // 创建用户权限
    BitSet_t* user_perms = bitset_create(32);
    bitset_set(user_perms, PERM_READ);
    bitset_set(user_perms, PERM_WRITE);
    
    // 创建管理员权限
    BitSet_t* admin_perms = bitset_create(32);
    bitset_set(admin_perms, PERM_READ);
    bitset_set(admin_perms, PERM_WRITE);
    bitset_set(admin_perms, PERM_DELETE);
    bitset_set(admin_perms, PERM_ADMIN);
    
    // 检查权限
    bool can_delete = bitset_test(user_perms, PERM_DELETE);
    printf("User can delete: %s\n", can_delete ? "true" : "false");
    
    can_delete = bitset_test(admin_perms, PERM_DELETE);
    printf("Admin can delete: %s\n", can_delete ? "true" : "false");
    
    // 检查是否拥有所有权限
    bool has_all = bitset_is_subset(user_perms, admin_perms);
    printf("User has admin's permissions: %s\n", has_all ? "true" : "false");
    
    bitset_destroy(user_perms);
    bitset_destroy(admin_perms);
}
```

### 6.5 迭代器

```c
void iterator_example(void) {
    BitSet_t* bitset = bitset_create(100);
    
    // 设置一些位
    bitset_set(bitset, 10);
    bitset_set(bitset, 20);
    bitset_set(bitset, 30);
    bitset_set(bitset, 40);
    
    // 使用迭代器遍历所有置位
    BitSetIterator_t it = bitset_iterator(bitset);
    printf("Set bits: ");
    while (bitset_iterator_has_next(&it)) {
        uint64_t bit = bitset_iterator_next(&it);
        printf("%lu ", bit);
    }
    printf("\n");
    
    bitset_destroy(bitset);
}
```

### 6.6 序列化

```c
void serialization_example(void) {
    BitSet_t* bitset = bitset_create(100);
    
    bitset_set(bitset, 10);
    bitset_set(bitset, 20);
    bitset_set(bitset, 30);
    
    // 转换为字符串
    String_t* str = bitset_to_string(bitset);
    printf("BitSet as string: %s\n", string_cstr(str));
    
    // 转换为字节数组
    uint64_t byte_count;
    uint8_t* bytes = bitset_to_bytes(bitset, &byte_count);
    printf("Bytes: %lu\n", byte_count);
    free(bytes);
    
    string_destroy(str);
    bitset_destroy(bitset);
}
```

## 7. 性能优化

### 7.1 时间复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| set() | O(1) | 设置位 |
| clear_bit() | O(1) | 清除位 |
| test() | O(1) | 测试位 |
| set_range() | O(n/64) | 设置范围 |
| count() | O(n/64) | 统计置位数 |
| find_first() | O(n/64) | 查找第一个置位 |
| and()/or()/xor() | O(n/64) | 位运算 |

### 7.2 空间复杂度

- **空间复杂度**：O(n/64)
- **内存效率**：每个bool只占1bit（对比：bool数组占1byte）

### 7.3 优化策略

- **批量操作**：使用memset批量设置/清除
- **编译器内置函数**：`__builtin_popcountll`、`__builtin_ctzll`
- **SIMD加速**：使用SIMD指令进行批量位运算

## 8. 线程安全

### 8.1 并发模型

```
Thread 1              Thread 2              Thread N
    │                      │                    │
    │ 设置位              │                    │
    │ bitset_set()        │                    │
    │                      │                    │
    │ ❌ 不支持并发        │                    │
    │ (需要外部同步)       │                    │
```

### 8.2 线程安全说明

- **BitSet本身**：非线程安全
- **外部同步**：如需多线程使用，请使用Mutex保护
- **替代方案**：每个线程使用独立的BitSet

## 9. 测试策略

### 9.1 单元测试

```c
void test_bitset_basic(void) {
    BitSet_t* bitset = bitset_create(100);
    
    bitset_set(bitset, 10);
    bitset_set(bitset, 20);
    
    assert(bitset_test(bitset, 10) == true);
    assert(bitset_test(bitset, 20) == true);
    assert(bitset_test(bitset, 30) == false);
    
    bitset_clear_bit(bitset, 10);
    assert(bitset_test(bitset, 10) == false);
    
    bitset_destroy(bitset);
}

void test_bitset_range(void) {
    BitSet_t* bitset = bitset_create(100);
    
    bitset_set_range(bitset, 10, 20);
    assert(bitset_count(bitset) == 20);
    
    bitset_clear_range(bitset, 10, 10);
    assert(bitset_count(bitset) == 10);
    
    bitset_destroy(bitset);
}

void test_bitset_bitwise(void) {
    BitSet_t* a = bitset_create(100);
    BitSet_t* b = bitset_create(100);
    
    bitset_set(a, 10);
    bitset_set(a, 20);
    bitset_set(b, 20);
    bitset_set(b, 30);
    
    bitset_and(a, b);
    assert(bitset_count(a) == 1);
    assert(bitset_test(a, 20) == true);
    
    bitset_destroy(a);
    bitset_destroy(b);
}
```

### 9.2 性能测试

```c
void test_bitset_performance(void) {
    BitSet_t* bitset = bitset_create(1000000);
    
    uint64_t start = platform_get_current_time_us();
    
    for (uint64_t i = 0; i < 1000000; i += 2) {
        bitset_set(bitset, i);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Performance: %lu us for 500K sets\n", end - start);
    
    bitset_destroy(bitset);
}
```

### 9.3 边界测试

```c
void test_bitset_edge_cases(void) {
    BitSet_t* bitset = bitset_create(100);
    
    // 空BitSet
    assert(bitset_count(bitset) == 0);
    assert(bitset_find_first(bitset) == -1);
    
    // 设置第0位
    bitset_set(bitset, 0);
    assert(bitset_test(bitset, 0) == true);
    
    // 超出容量自动扩容
    bitset_set(bitset, 200);
    assert(bitset_test(bitset, 200) == true);
    
    bitset_destroy(bitset);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 压缩存储：对稀疏位集使用压缩算法
- 并行操作：多线程并行位运算
- 持久化：保存到文件、从文件加载
- 位图索引：高效的位图查询

### 10.2 性能优化

- SIMD加速：使用AVX2指令集
- 缓存优化：优化内存访问模式
- 分块存储：减少缓存未命中
