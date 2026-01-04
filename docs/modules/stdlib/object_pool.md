# ObjectPool 模块设计文档

## 1. 模块概述

**模块名称**：ObjectPool
**所属层级**：Standard Library Layer
**文件路径**：`src/stdlib/include/object_pool.h`, `src/stdlib/src/object_pool.c`
**职责**：提供通用对象池，高效复用对象

### 1.1 设计目标

- 对象复用：高效复用对象，减少分配开销
- 通用设计：支持任意类型的对象
- 自动初始化：对象获取时自动初始化
- 自动清理：对象归还时自动清理
- 线程安全：支持多线程并发访问

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 对象池创建 | 创建通用对象池 |
| 对象获取 | 从池中获取对象 |
| 对象归还 | 将对象归还到池 |
| 统计信息 | 获取池的使用统计 |
| 缩容/扩容 | 调整池的大小 |

## 2. 数据结构设计

### 2.1 对象节点

```c
typedef struct ObjectNode {
    void* object;             // 对象指针
    struct ObjectNode* next;  // 下一个节点（空闲链表）
    bool in_use;               // 是否在使用中
    size_t object_size;       // 对象大小
} ObjectNode_t;
```

### 2.2 对象池

```c
typedef void (*ObjectInitFunc)(void* object, void* user_data);
typedef void (*ObjectCleanupFunc)(void* object, void* user_data);

typedef struct ObjectPool {
    char name[64];           // 池名称
    size_t object_size;      // 对象大小
    size_t initial_objects;  // 初始对象数
    size_t max_objects;      // 最大对象数
    size_t current_objects;   // 当前对象数

    // 对象数组
    ObjectNode_t* nodes;      // 对象节点数组
    ObjectNode_t* free_list;  // 空闲链表

    // 初始化和清理函数
    ObjectInitFunc init_func;     // 初始化函数
    ObjectCleanupFunc cleanup_func; // 清理函数
    void* user_data;               // 用户数据

    // 统计信息
    uint64_t total_acquires;       // 总获取次数
    uint64_t total_releases;       // 总释放次数
    uint64_t peak_used;            // 峰值使用量

    // 线程安全
    Mutex_t* mutex;              // 互斥锁
    bool thread_safe;            // 是否线程安全
} ObjectPool_t;
```

### 2.3 对象池配置

```c
typedef struct ObjectPoolConfig {
    char name[64];              // 池名称
    size_t object_size;         // 对象大小
    size_t initial_objects;     // 初始对象数
    size_t max_objects;         // 最大对象数
    ObjectInitFunc init_func;    // 初始化函数
    ObjectCleanupFunc cleanup_func;  // 清理函数
    void* user_data;            // 用户数据
    bool thread_safe;           // 是否线程安全
} ObjectPoolConfig_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建对象池
ObjectPool_t* object_pool_create(size_t object_size, size_t initial_objects);

// 创建对象池（指定配置）
ObjectPool_t* object_pool_create_with_config(
    const ObjectPoolConfig_t* config);

// 销毁对象池
void object_pool_destroy(ObjectPool_t* pool);
```

### 3.2 对象操作

```c
// 获取对象
void* object_pool_acquire(ObjectPool_t* pool);

// 归还对象
void object_pool_release(ObjectPool_t* pool, void* object);
```

### 3.3 对象管理

```c
// 扩容对象池
int object_pool_expand(ObjectPool_t* pool, size_t add_count);

// 缩容对象池
int object_pool_shrink(ObjectPool_t* pool);

// 获取空闲对象数
size_t object_pool_get_free_count(const ObjectPool_t* pool);

// 获取已用对象数
size_t object_pool_get_used_count(const ObjectPool_t* pool);
```

### 3.4 统计信息

```c
// 获取对象池统计信息
typedef struct ObjectPoolStats {
    char name[64];              // 池名称
    size_t object_size;         // 对象大小
    size_t total_objects;       // 总对象数
    size_t used_objects;        // 已用对象数
    size_t free_objects;        // 空闲对象数
    uint64_t total_acquires;   // 总获取次数
    uint64_t total_releases;   // 总释放次数
    uint64_t peak_used;        // 峰值使用量
} ObjectPoolStats_t;

ObjectPoolStats_t object_pool_get_stats(const ObjectPool_t* pool);
```

### 3.5 线程安全

```c
// 设置线程安全
void object_pool_set_thread_safe(ObjectPool_t* pool, bool safe);

// 获取线程安全状态
bool object_pool_is_thread_safe(const ObjectPool_t* pool);
```

## 4. 架构设计

### 4.1 ObjectPool架构

```
┌─────────────────────────────────────────┐
│            ObjectPool Module            │
├─────────────────────────────────────────┤
│  Pool Management                         │
│  - create/destroy                        │
│  - expand/shrink                         │
├─────────────────────────────────────────┤
│  Object Operations                        │
│  - acquire/release                       │
│  - init/cleanup callbacks              │
├─────────────────────────────────────────┤
│  Statistics                              │
│  - get stats                            │
│  - get_free/used count                 │
├─────────────────────────────────────────┤
│  Thread-Safety                          │
│  - set thread safe                      │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
ObjectArray  Mutex
（对象数组）   （互斥锁）
```

### 4.2 对象获取流程

```
object_pool_acquire()
        │
        ├─> 检查空闲链表
        │     ├─> 有空闲对象?
        │     │     ├─> Yes ──> 从空闲链表取出
        │     │     │            ├─> 调用init_func（如果有）
        │     │     │            ├─> 标记为使用中
        │     │     │            └─> 返回对象
        │     │     │
        │     │     └─> No ──> 检查是否可以扩容
        │     │                   ├─> 可扩容?
        │     │                   │     ├─> Yes ──> 扩容
        │     │                   │     │        ├─> 分配新对象
        │     │                   │     │        └─> 返回新对象
        │     │                   │     └─> No ──> 返回NULL
        │     │                   │
        │     └─────────────────────┴────────> 返回NULL
        │
        └─> 返回void* or NULL
```

### 4.3 对象归还流程

```
object_pool_release(object)
        │
        ├─> 检查object是否在池中
        │     ├─> 不在池中 ──> 直接返回（或错误）
        │     └─> 在池中 ──> 继续
        │
        ├─> 调用cleanup_func（如果有）
        │
        ├─> 标记为空闲
        │     ├─> node->in_use = false
        │
        ├─> 添加到空闲链表
        │     ├─> node->next = pool->free_list
        │     └─> pool->free_list = node
        │
        └─> 返回
```

## 5. 实现细节

### 5.1 创建对象池

```c
ObjectPool_t* object_pool_create(size_t object_size, size_t initial_objects) {
    ObjectPoolConfig_t config;
    config.name[0] = '\0';
    config.object_size = object_size;
    config.initial_objects = initial_objects;
    config.max_objects = SIZE_MAX;
    config.init_func = NULL;
    config.cleanup_func = NULL;
    config.user_data = NULL;
    config.thread_safe = false;

    return object_pool_create_with_config(&config);
}

ObjectPool_t* object_pool_create_with_config(
    const ObjectPoolConfig_t* config) {

    ObjectPool_t* pool = malloc(sizeof(ObjectPool_t));
    if (!pool) return NULL;

    memset(pool, 0, sizeof(ObjectPool_t));

    // 初始化基本信息
    if (config->name[0] != '\0') {
        strncpy(pool->name, config->name, sizeof(pool->name));
    }

    pool->object_size = config->object_size;
    pool->initial_objects = config->initial_objects;
    pool->max_objects = config->max_objects;
    pool->current_objects = 0;
    pool->init_func = config->init_func;
    pool->cleanup_func = config->cleanup_func;
    pool->user_data = config->user_data;

    // 分配对象节点数组
    pool->nodes = calloc(config->initial_objects, sizeof(ObjectNode_t));
    if (!pool->nodes) {
        free(pool);
        return NULL;
    }

    // 初始化对象
    for (size_t i = 0; i < config->initial_objects; ++i) {
        ObjectNode_t* node = &pool->nodes[i];

        node->object = malloc(config->object_size);
        if (!node->object) {
            // 清理已分配的内存
            for (size_t j = 0; j < i; ++j) {
                free(pool->nodes[j].object);
            }
            free(pool->nodes);
            free(pool);
            return NULL;
        }

        node->object_size = config->object_size;
        node->in_use = false;

        // 初始化对象
        if (pool->init_func) {
            pool->init_func(node->object, pool->user_data);
        }

        // 添加到空闲链表
        node->next = pool->free_list;
        pool->free_list = node;
    }

    pool->current_objects = config->initial_objects;
    pool->total_acquires = 0;
    pool->total_releases = 0;
    pool->peak_used = 0;

    // 创建互斥锁（如果需要）
    pool->thread_safe = config->thread_safe;
    if (pool->thread_safe) {
        pool->mutex = mutex_create();
        if (!pool->mutex) {
            // 清理已分配的内存
            for (size_t i = 0; i < pool->current_objects; ++i) {
                free(pool->nodes[i].object);
            }
            free(pool->nodes);
            free(pool);
            return NULL;
        }
    } else {
        pool->mutex = NULL;
    }

    return pool;
}
```

### 5.2 获取对象

```c
void* object_pool_acquire(ObjectPool_t* pool) {
    if (!pool) return NULL;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 检查空闲链表
    ObjectNode_t* node = pool->free_list;
    if (!node) {
        // 空闲链表为空，尝试扩容
        if (!object_pool_expand(pool, pool->initial_objects / 2)) {
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return NULL;
        }

        node = pool->free_list;
        if (!node) {
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return NULL;
        }
    }

    // 从空闲链表移除
    pool->free_list = node->next;

    // 标记为使用中
    node->in_use = true;

    // 重新初始化对象
    if (pool->init_func) {
        pool->init_func(node->object, pool->user_data);
    }

    pool->total_acquires++;

    // 更新峰值
    size_t used_count = pool->current_objects - get_free_count(pool);
    if (used_count > pool->peak_used) {
        pool->peak_used = used_count;
    }

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }

    return node->object;
}
```

### 5.3 归还对象

```c
void object_pool_release(ObjectPool_t* pool, void* object) {
    if (!pool || !object) return;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 查找对应的节点
    ObjectNode_t* node = NULL;
    for (size_t i = 0; i < pool->current_objects; ++i) {
        if (pool->nodes[i].object == object) {
            node = &pool->nodes[i];
            break;
        }
    }

    if (!node) {
        // 不在池中
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return;
    }

    // 清理对象
    if (pool->cleanup_func) {
        pool->cleanup_func(node->object, pool->user_data);
    }

    // 添加到空闲链表
    node->in_use = false;
    node->next = pool->free_list;
    pool->free_list = node;

    pool->total_releases++;

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }
}
```

### 5.4 扩容对象池

```c
static size_t get_free_count(const ObjectPool_t* pool) {
    size_t count = 0;
    ObjectNode_t* node = pool->free_list;

    while (node) {
        count++;
        node = node->next;
    }

    return count;
}

int object_pool_expand(ObjectPool_t* pool, size_t add_count) {
    if (!pool || add_count == 0) return -1;

    if (pool->thread_safe) {
        mutex_lock(pool->mutex);
    }

    // 检查是否超过最大值
    if (pool->current_objects + add_count > pool->max_objects) {
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return -1;
    }

    // 重新分配节点数组
    ObjectNode_t* new_nodes = realloc(pool->nodes,
                                        (pool->current_objects + add_count) *
                                        sizeof(ObjectNode_t));
    if (!new_nodes) {
        if (pool->thread_safe) {
            mutex_unlock(pool->mutex);
        }
        return -1;
    }

    pool->nodes = new_nodes;

    // 初始化新对象
    for (size_t i = pool->current_objects;
         i < pool->current_objects + add_count; ++i) {
        ObjectNode_t* node = &pool->nodes[i];

        node->object = malloc(pool->object_size);
        if (!node->object) {
            // 清理新分配的对象
            for (size_t j = pool->current_objects; j < i; ++j) {
                free(pool->nodes[j].object);
            }
            if (pool->thread_safe) {
                mutex_unlock(pool->mutex);
            }
            return -1;
        }

        node->object_size = pool->object_size;
        node->in_use = false;

        // 初始化对象
        if (pool->init_func) {
            pool->init_func(node->object, pool->user_data);
        }

        // 添加到空闲链表
        node->next = pool->free_list;
        pool->free_list = node;
    }

    pool->current_objects += add_count;

    if (pool->thread_safe) {
        mutex_unlock(pool->mutex);
    }

    return 0;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "object_pool.h"

// 简单对象
typedef struct MyObject {
    int id;
    char name[32];
    double value;
} MyObject_t;

int main(void) {
    // 创建对象池
    ObjectPool_t* pool = object_pool_create(sizeof(MyObject_t), 10);

    // 获取对象
    MyObject_t* obj1 = (MyObject_t*)object_pool_acquire(pool);
    MyObject_t* obj2 = (MyObject_t*)object_pool_acquire(pool);

    // 使用对象
    obj1->id = 1;
    strcpy(obj1->name, "Object1");
    obj1->value = 3.14;

    obj2->id = 2;
    strcpy(obj2->name, "Object2");
    obj2->value = 2.71;

    printf("Obj1: %d, %s, %.2f\n", obj1->id, obj1->name, obj1->value);
    printf("Obj2: %d, %s, %.2f\n", obj2->id, obj2->name, obj2->value);

    // 归还对象
    object_pool_release(pool, obj1);
    object_pool_release(pool, obj2);

    // 销毁对象池
    object_pool_destroy(pool);

    return 0;
}
```

### 6.2 带初始化/清理函数

```c
// 初始化函数
void init_my_object(void* object, void* user_data) {
    MyObject_t* obj = (MyObject_t*)object;
    memset(obj, 0, sizeof(MyObject_t));
    obj->id = -1;
    strcpy(obj->name, "Unnamed");
    obj->value = 0.0;
}

// 清理函数
void cleanup_my_object(void* object, void* user_data) {
    MyObject_t* obj = (MyObject_t*)object;
    printf("Cleaning object: id=%d, name=%s\n", obj->id, obj->name);
}

int main(void) {
    // 创建带初始化/清理的对象池
    ObjectPoolConfig_t config;
    config.object_size = sizeof(MyObject_t);
    config.initial_objects = 10;
    config.max_objects = 100;
    config.init_func = init_my_object;
    config.cleanup_func = cleanup_my_object;
    config.thread_safe = false;

    ObjectPool_t* pool = object_pool_create_with_config(&config);

    // 获取对象（自动初始化）
    MyObject_t* obj = (MyObject_t*)object_pool_acquire(pool);
    printf("After acquire: id=%d, name=%s\n", obj->id, obj->name);

    // 使用对象
    obj->id = 100;
    strcpy(obj->name, "TestObject");

    // 归还对象（自动清理）
    object_pool_release(pool, obj);

    object_pool_destroy(pool);

    return 0;
}
```

### 6.3 线程安全使用

```c
#include "thread.h"

void* worker(void* arg) {
    ObjectPool_t* pool = (ObjectPool_t*)arg;

    for (int i = 0; i < 1000; ++i) {
        MyObject_t* obj = (MyObject_t*)object_pool_acquire(pool);
        if (!obj) continue;

        // 使用对象
        obj->id = i;
        obj->value = (double)i / 100.0;

        // 归还对象
        object_pool_release(pool, obj);
    }

    return NULL;
}

int main(void) {
    // 创建线程安全的对象池
    ObjectPoolConfig_t config;
    config.object_size = sizeof(MyObject_t);
    config.initial_objects = 100;
    config.max_objects = 1000;
    config.init_func = NULL;
    config.cleanup_func = NULL;
    config.thread_safe = true;

    ObjectPool_t* pool = object_pool_create_with_config(&config);

    // 创建多个线程
    const int THREAD_COUNT = 10;
    Thread_t threads[THREAD_COUNT];

    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_create(&threads[i], worker, pool);
    }

    // 等待完成
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_join(&threads[i]);
    }

    // 获取统计
    ObjectPoolStats_t stats = object_pool_get_stats(pool);
    printf("Total acquires: %lu\n", stats.total_acquires);
    printf("Total releases: %lu\n", stats.total_releases);

    object_pool_destroy(pool);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 空闲链表：O(1)获取和归还
- 对象复用：减少内存分配
- 批量初始化：初始化时批量操作
- 缓存友好：连续内存布局

### 7.2 性能考虑

- 获取复杂度：O(1)（最坏O(n)，需要扩容时）
- 归还复杂度：O(1)
- 内存开销：对象节点开销+对象内存
- 适用场景：频繁创建销毁的对象

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个池一个锁
- 可选配置：用户可选择是否线程安全

## 9. 测试策略

### 9.1 单元测试

```c
void test_object_pool_basic(void) {
    ObjectPool_t* pool = object_pool_create(sizeof(int), 10);

    // 获取对象
    int* obj1 = (int*)object_pool_acquire(pool);
    int* obj2 = (int*)object_pool_acquire(pool);
    assert(obj1 != NULL);
    assert(obj2 != NULL);
    assert(obj1 != obj2);

    // 使用对象
    *obj1 = 100;
    *obj2 = 200;

    // 归还对象
    object_pool_release(pool, obj1);
    object_pool_release(pool, obj2);

    // 验证复用
    int* obj3 = (int*)object_pool_acquire(pool);
    assert(obj3 == obj1 || obj3 == obj2);

    object_pool_destroy(pool);
}
```

### 9.2 性能测试

```c
void test_object_pool_performance(void) {
    ObjectPool_t* pool = object_pool_create(sizeof(int), 100);

    uint64_t start = platform_get_current_time_us();

    // 获取/归还100万次
    for (int i = 0; i < 1000000; ++i) {
        int* obj = (int*)object_pool_acquire(pool);
        *obj = i;
        object_pool_release(pool, obj);
    }

    uint64_t elapsed = platform_get_current_time_us() - start;

    printf("Acquired/Released 1M objects in %lu us (%.0f ops/sec)\n",
           elapsed, 2000000.0 / (elapsed / 1000000.0));

    object_pool_destroy(pool);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 多类型池：支持多种类型的对象池
- 对象分组：按优先级分组对象
- 自适应扩容：根据使用模式自动调整
- 性能监控：更详细的性能统计

### 10.2 性能优化

- 无锁实现：原子操作实现无锁池
- 对象预热：启动时预创建对象
- 懒初始化：延迟初始化对象
- 缓存优化：更优的缓存布局
