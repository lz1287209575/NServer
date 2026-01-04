# HashMap 模块设计文档

## 1. 模块概述

**模块名称**：HashMap  
**所属层级**：Standard Library Layer  
**文件路径**：`src/stdlib/include/hash_map.h`, `src/stdlib/src/hash_map.c`  
**职责**：提供高效的哈希表实现

### 1.1 设计目标

- 高性能：O(1)平均查找、插入、删除
- 低冲突：优秀的哈希函数
- 内存高效：开放寻址法，节省内存
- 线程安全：支持并发访问（可选）
- 自动扩容：负载因子控制

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 基本操作 | 插入、查找、删除、更新 |
| 迭代器 | 遍历所有键值对 |
| 自动扩容 | 负载因子超过阈值时扩容 |
| 线程安全 | 可选的读写锁支持 |
| 内存管理 | 支持自定义分配器 |

## 2. 数据结构设计

### 2.1 哈希表结构

```c
typedef struct HashMapEntry {
    uint64_t hash;          // 哈希值
    const char* key;         // 键
    void* value;            // 值
    HashMapEntry_t* next;   // 下一个节点（链地址法）或 tombstone（开放寻址）
} HashMapEntry_t;

typedef struct HashMap {
    HashMapEntry_t* entries;  // 条目数组
    uint64_t capacity;        // 容量（必须是2的幂）
    uint64_t size;           // 当前元素数量
    uint64_t tombstone_count; // 墓碑标记数量（开放寻址）
    float load_factor;        // 负载因子
    Mutex_t mutex;            // 互斥锁（可选）
    MemoryAllocator_t* allocator; // 内存分配器
} HashMap_t;
```

### 2.2 迭代器

```c
typedef struct HashMapIterator {
    HashMap_t* map;
    uint64_t current_index;
    HashMapEntry_t* current_entry;
} HashMapIterator_t;
```

## 3. 核心接口设计

### 3.1 创建/销毁

```c
// 创建哈希表（使用默认容量16）
HashMap_t* hash_map_create(void);

// 创建哈希表（指定初始容量）
HashMap_t* hash_map_create_with_capacity(uint64_t capacity);

// 创建哈希表（指定分配器）
HashMap_t* hash_map_create_with_allocator(MemoryAllocator_t* allocator);

// 销毁哈希表（不释放value）
void hash_map_destroy(HashMap_t* map);

// 销毁哈希表（释放value，需要释放函数）
void hash_map_destroy_with_callback(HashMap_t* map,
                                   void (*destroy_value)(void* value));
```

### 3.2 基本操作

```c
// 插入键值对
int hash_map_put(HashMap_t* map, const char* key, void* value);

// 获取值
void* hash_map_get(const HashMap_t* map, const char* key);

// 获取值（带默认值）
void* hash_map_get_or_default(const HashMap_t* map, const char* key, void* default_value);

// 删除键值对
int hash_map_remove(HashMap_t* map, const char* key);

// 更新键值对
int hash_map_update(HashMap_t* map, const char* key, void* new_value);

// 检查键是否存在
bool hash_map_contains(const HashMap_t* map, const char* key);
```

### 3.3 批量操作

```c
// 清空哈希表
void hash_map_clear(HashMap_t* map);

// 获取大小
uint64_t hash_map_size(const HashMap_t* map);

// 获取容量
uint64_t hash_map_capacity(const HashMap_t* map);

// 检查是否为空
bool hash_map_is_empty(const HashMap_t* map);
```

### 3.4 迭代器操作

```c
// 创建迭代器
HashMapIterator_t hash_map_iterator_create(HashMap_t* map);

// 获取下一个条目
bool hash_map_iterator_next(HashMapIterator_t* iter,
                           const char** key, void** value);

// 销毁迭代器
void hash_map_iterator_destroy(HashMapIterator_t* iter);
```

### 3.5 配置接口

```c
// 设置负载因子
int hash_map_set_load_factor(HashMap_t* map, float factor);

// 获取负载因子
float hash_map_get_load_factor(const HashMap_t* map);

// 预分配空间（避免扩容）
int hash_map_reserve(HashMap_t* map, uint64_t capacity);

// 收缩哈希表（释放多余空间）
int hash_map_shrink_to_fit(HashMap_t* map);
```

### 3.6 线程安全操作（可选）

```c
// 加锁读
void* hash_map_get_locked(HashMap_t* map, const char* key);

// 加锁写
int hash_map_put_locked(HashMap_t* map, const char* key, void* value);

// 解锁
void hash_map_unlock(HashMap_t* map);
```

## 4. 架构设计

### 4.1 HashMap模块架构

```
┌─────────────────────────────────────────────────┐
│              HashMap Module                    │
├─────────────────────────────────────────────────┤
│  API Layer                                     │
│  - hash_map_create()                          │
│  - hash_map_put/get/remove()                   │
├─────────────────────────────────────────────────┤
│  Hash Function                                 │
│  - FNV-1a / XXH32                           │
├─────────────────────────────────────────────────┤
│  Collision Resolution                          │
│  - Open Addressing (Linear Probing)           │
│  - Chaining (Linked List)                      │
├─────────────────────────────────────────────────┤
│  Memory Management                             │
│  - MemoryAllocator                            │
└─────────────────────────────────────────────────┘
```

### 4.2 开放寻址法

```
Index: 0    1    2    3    4    5    6    7
       │    │    │    │    │    │    │    │
       │ k1 │    │ k2 │    │    │    │ k3 │
       │ v1 │    │ v2 │    │    │    │ v3 │
       │    │    │    │    │    │    │    │

查找流程：
1. 计算hash(key)
2. index = hash % capacity
3. linear probing until found or empty
```

### 4.3 自动扩容流程

```
Current HashMap (Size: 6, Capacity: 8)
Load Factor: 6/8 = 0.75 (> 0.75 Threshold)

Trigger Resize

New HashMap (Capacity: 16)
Rehash all entries

┌─────────────┐    Resize    ┌─────────────┐
│ Old (cap=8)│ ─────────> │ New (cap=16)│
└─────────────┘              └─────────────┘
```

## 5. 实现细节

### 5.1 哈希函数

```c
// FNV-1a哈希算法
static uint64_t fnv1a_hash(const char* key) {
    const uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
    const uint64_t FNV_PRIME = 1099511628211ULL;
    
    uint64_t hash = FNV_OFFSET_BASIS;
    for (; *key; ++key) {
        hash ^= (uint64_t)(*key);
        hash *= FNV_PRIME;
    }
    return hash;
}

// 计算索引（容量必须是2的幂）
static uint64_t hash_to_index(uint64_t hash, uint64_t capacity) {
    return hash & (capacity - 1);
}
```

### 5.2 插入操作（开放寻址）

```c
int hash_map_put(HashMap_t* map, const char* key, void* value) {
    uint64_t hash = fnv1a_hash(key);
    uint64_t index = hash_to_index(hash, map->capacity);
    
    uint64_t first_tombstone = UINT64_MAX;
    
    while (1) {
        HashMapEntry_t* entry = &map->entries[index];
        
        if (entry->key == NULL) {
            // 找到空位，插入
            if (first_tombstone != UINT64_MAX) {
                // 使用之前的墓碑位置
                entry = &map->entries[first_tombstone];
            }
            
            entry->hash = hash;
            entry->key = key;
            entry->value = value;
            entry->next = NULL;
            
            map->size++;
            
            // 检查扩容
            if (map->size >= map->load_factor * map->capacity) {
                hash_map_resize(map, map->capacity * 2);
            }
            
            return 0;
        }
        
        if (entry->hash == hash && strcmp(entry->key, key) == 0) {
            // 键已存在，更新值
            entry->value = value;
            return 0;
        }
        
        if (entry->tombstone && first_tombstone == UINT64_MAX) {
            // 记录第一个墓碑位置
            first_tombstone = index;
        }
        
        // 线性探测下一个位置
        index = (index + 1) & (map->capacity - 1);
    }
}
```

### 5.3 查找操作

```c
void* hash_map_get(const HashMap_t* map, const char* key) {
    uint64_t hash = fnv1a_hash(key);
    uint64_t index = hash_to_index(hash, map->capacity);
    
    HashMapEntry_t* entry;
    
    while (1) {
        entry = &map->entries[index];
        
        if (entry->key == NULL) {
            // 找到空位，键不存在
            return NULL;
        }
        
        if (entry->hash == hash && strcmp(entry->key, key) == 0) {
            // 找到匹配的键
            return entry->value;
        }
        
        if (entry->tombstone) {
            // 跳过墓碑
        }
        
        // 线性探测下一个位置
        index = (index + 1) & (map->capacity - 1);
    }
}
```

### 5.4 删除操作

```c
int hash_map_remove(HashMap_t* map, const char* key) {
    uint64_t hash = fnv1a_hash(key);
    uint64_t index = hash_to_index(hash, map->capacity);
    
    HashMapEntry_t* entry;
    
    while (1) {
        entry = &map->entries[index];
        
        if (entry->key == NULL && !entry->tombstone) {
            // 找到空位且不是墓碑，键不存在
            return -1;
        }
        
        if (entry->hash == hash && strcmp(entry->key, key) == 0) {
            // 找到匹配的键，标记为墓碑
            entry->tombstone = true;
            entry->key = NULL;
            entry->value = NULL;
            map->size--;
            return 0;
        }
        
        // 线性探测下一个位置
        index = (index + 1) & (map->capacity - 1);
    }
}
```

### 5.5 扩容操作

```c
int hash_map_resize(HashMap_t* map, uint64_t new_capacity) {
    // 保存旧数据
    HashMapEntry_t* old_entries = map->entries;
    uint64_t old_capacity = map->capacity;
    uint64_t old_size = map->size;
    
    // 分配新数组
    map->entries = calloc(new_capacity, sizeof(HashMapEntry_t));
    if (!map->entries) {
        return -1;
    }
    
    map->capacity = new_capacity;
    map->size = 0;
    map->tombstone_count = 0;
    
    // 重新哈希所有有效条目
    for (uint64_t i = 0; i < old_capacity; ++i) {
        HashMapEntry_t* old_entry = &old_entries[i];
        
        if (old_entry->key != NULL && !old_entry->tombstone) {
            hash_map_put(map, old_entry->key, old_entry->value);
        }
    }
    
    // 释放旧数组
    free(old_entries);
    
    return 0;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "hash_map.h"

int main(void) {
    // 创建哈希表
    HashMap_t* map = hash_map_create();
    
    // 插入键值对
    hash_map_put(map, "name", "Alice");
    hash_map_put(map, "age", "25");
    hash_map_put(map, "city", "New York");
    
    // 查找值
    const char* name = (const char*)hash_map_get(map, "name");
    printf("Name: %s\n", name);
    
    // 更新值
    hash_map_update(map, "age", "26");
    
    // 删除键值对
    hash_map_remove(map, "city");
    
    // 检查键是否存在
    if (hash_map_contains(map, "name")) {
        printf("Key 'name' exists\n");
    }
    
    // 获取大小
    printf("Size: %lu\n", hash_map_size(map));
    
    // 清空哈希表
    hash_map_clear(map);
    
    // 销毁哈希表
    hash_map_destroy(map);
    return 0;
}
```

### 6.2 迭代器使用

```c
void iterator_example(void) {
    HashMap_t* map = hash_map_create();
    
    // 插入多个键值对
    hash_map_put(map, "key1", "value1");
    hash_map_put(map, "key2", "value2");
    hash_map_put(map, "key3", "value3");
    
    // 遍历所有键值对
    HashMapIterator_t iter = hash_map_iterator_create(map);
    const char* key;
    void* value;
    
    while (hash_map_iterator_next(&iter, &key, &value)) {
        printf("Key: %s, Value: %s\n", key, (char*)value);
    }
    
    hash_map_iterator_destroy(iter);
    hash_map_destroy(map);
}
```

### 6.3 预分配空间

```c
void reserve_example(void) {
    // 预分配1000个槽位（避免频繁扩容）
    HashMap_t* map = hash_map_create_with_capacity(1024);
    
    // 快速插入1000个键值对
    for (int i = 0; i < 1000; ++i) {
        char key[32];
        snprintf(key, sizeof(key), "key%d", i);
        hash_map_put(map, key, (void*)(uint64_t)i);
    }
    
    // 没有扩容，性能更好
    printf("Size: %lu, Capacity: %lu\n", 
           hash_map_size(map), hash_map_capacity(map));
    
    hash_map_destroy(map);
}
```

### 6.4 自定义值释放

```c
void free_value(void* value) {
    free(value);
}

void custom_cleanup_example(void) {
    HashMap_t* map = hash_map_create();
    
    // 插入动态分配的值
    for (int i = 0; i < 100; ++i) {
        char* value = malloc(32);
        snprintf(value, 32, "value%d", i);
        hash_map_put(map, format("key%d", i), value);
    }
    
    // 销毁哈希表并释放所有值
    hash_map_destroy_with_callback(map, free_value);
}
```

## 7. 性能优化

### 7.1 哈希函数

- FNV-1a：优秀的分布性
- XXH32：极快的哈希（可选）
- CityHash：优秀的哈希质量（可选）

### 7.2 冲突解决

- 开放寻址：节省内存，缓存友好
- 线性探测：简单，缓存友好
- 二次探测：减少聚集（可选）

### 7.3 内存优化

- 2的幂容量：快速取模
- 墓碑标记：避免重新哈希
- 紧凑存储：减少内存占用

### 7.4 自动扩容

- 负载因子控制（默认0.75）
- 倍数扩容：容量翻倍
- 批量插入时预分配

## 8. 线程安全

### 8.1 并发模型

```
Thread 1                Thread 2                Thread N
   │                       │                       │
   │ hash_map_put()        │                       │
   │ ──────────────>       │                       │
   │   lock mutex          │                       │
   │                       │                       │
   │   insert/update       │                       │
   │                       │                       │
   │   unlock mutex        │                       │
   │                       │                       │
   │                       │ hash_map_get()        │
   │                       │ ──────────────>       │
   │                       │   lock mutex          │
   │                       │                       │
   │                       │   read                │
   │                       │                       │
   │                       │   unlock mutex        │
```

### 8.2 锁策略

- 粗粒度锁：整个哈希表一个锁
- 细粒度锁：每个bucket一个锁（可选）
- 读写锁：读多写少场景（可选）
- 无锁哈希：CAS操作（高级）

## 9. 测试策略

### 9.1 单元测试

```c
void test_hash_map_basic(void) {
    HashMap_t* map = hash_map_create();
    
    hash_map_put(map, "key1", "value1");
    assert(hash_map_contains(map, "key1"));
    
    const char* value = (const char*)hash_map_get(map, "key1");
    assert(strcmp(value, "value1") == 0);
    
    hash_map_remove(map, "key1");
    assert(!hash_map_contains(map, "key1"));
    
    hash_map_destroy(map);
}

void test_hash_map_resize(void) {
    HashMap_t* map = hash_map_create_with_capacity(4);
    
    // 插入足够多的元素触发扩容
    for (int i = 0; i < 10; ++i) {
        char key[32];
        snprintf(key, sizeof(key), "key%d", i);
        hash_map_put(map, key, (void*)(uint64_t)i);
    }
    
    // 验证扩容发生
    assert(hash_map_capacity(map) > 4);
    
    // 验证所有元素都存在
    for (int i = 0; i < 10; ++i) {
        char key[32];
        snprintf(key, sizeof(key), "key%d", i);
        void* value = hash_map_get(map, key);
        assert((uint64_t)value == i);
    }
    
    hash_map_destroy(map);
}
```

### 9.2 性能测试

```c
void test_hash_map_performance(void) {
    HashMap_t* map = hash_map_create_with_capacity(1000000);
    
    uint64_t start = platform_get_current_time_us();
    
    // 插入100万个键值对
    for (int i = 0; i < 1000000; ++i) {
        char key[32];
        snprintf(key, sizeof(key), "key%d", i);
        hash_map_put(map, key, (void*)(uint64_t)i);
    }
    
    uint64_t end = platform_get_current_time_us();
    printf("Insert 1M items: %lu us\n", end - start);
    
    start = platform_get_current_time_us();
    
    // 查找100万个键值对
    for (int i = 0; i < 1000000; ++i) {
        char key[32];
        snprintf(key, sizeof(key), "key%d", i);
        void* value = hash_map_get(map, key);
        assert((uint64_t)value == i);
    }
    
    end = platform_get_current_time_us();
    printf("Lookup 1M items: %lu us\n", end - start);
    
    hash_map_destroy(map);
}
```

### 9.3 压力测试

```c
void test_hash_map_stress(void) {
    HashMap_t* map = hash_map_create();
    
    // 随机插入、查找、删除
    srand(time(NULL));
    
    for (int i = 0; i < 1000000; ++i) {
        int op = rand() % 3;
        
        if (op == 0) {
            // 插入
            char key[32];
            snprintf(key, sizeof(key), "key%d", rand());
            hash_map_put(map, key, (void*)(uint64_t)i);
        } else if (op == 1) {
            // 查找
            if (map->size > 0) {
                int idx = rand() % map->size;
                // ... 查找第idx个键 ...
            }
        } else {
            // 删除
            if (map->size > 0) {
                int idx = rand() % map->size;
                // ... 删除第idx个键 ...
            }
        }
    }
    
    hash_map_destroy(map);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 自定义哈希函数：支持用户提供哈希函数
- 自定义比较函数：支持复杂键类型
- 值类型安全：类型安全的值访问
- 持久化：序列化到文件

### 10.2 性能优化

- Robin Hood哈希：减少探测距离
- Cuckoo哈希：多哈希函数
- SIMD加速：批量查找
- 缓存优化：缓存行对齐

### 10.3 线程优化

- 分片哈希：减少锁竞争
- 无锁哈希：完全无锁实现
- RCU：读-复制-更新
