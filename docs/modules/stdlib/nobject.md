# NObject 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: NObject（对象基类）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - MemoryAllocator（内存分配器）
  - Atomic（原子操作）
- **被依赖模块**: 
  - NClass（类定义）
  - VirtualTable（虚函数表）

### 1.2 设计目标
- 提供C语言的对象基类
- 实现引用计数
- 支持多态
- 提供对象生命周期管理
- 支持RTTI

### 1.3 核心功能
- 创建和销毁对象
- 引用计数管理
- 虚函数调用
- 类型检查
- 对象克隆

## 2. 数据结构设计

```c
typedef struct NObject {
    void* vtable;          // 虚函数表
    size_t class_size;    // 类大小
    atomic_int_t ref_count; // 引用计数
    char* class_name;     // 类名
    void* private_data;    // 私有数据
} NObject;

typedef enum NObjectFlag {
    NOBJECT_FLAG_NONE = 0,
    NOBJECT_FLAG_IMMUTABLE = 1 << 0,
    NOBJECT_FLAG_CONST = 1 << 1
} NObjectFlag;

typedef struct NObjectStats {
    size_t total_objects;
    size_t active_objects;
    size_t total_memory;
    size_t leaked_objects;
} NObjectStats;
```

## 3. 核心接口设计

```c
// 基础接口
int nobject_init(NObject* obj, void* vtable, const char* class_name);
int nobject_cleanup(NObject* obj);
int nobject_retain(NObject* obj);
int nobject_release(NObject* obj);
atomic_int_t nobject_get_ref_count(NObject* obj);

// 虚函数调用
void* nobject_call_virtual(NObject* obj, int method_index, ...);

// 类型检查
bool nobject_is_kind_of(NObject* obj, const char* class_name);
const char* nobject_get_class_name(NObject* obj);
size_t nobject_get_class_size(NObject* obj);

// 对象操作
int nobject_clone(NObject* obj, NObject** clone);
int nobject_deep_copy(NObject* dest, NObject* src);
int nobject_equals(NObject* a, NObject* b);
int nobject_hash(NObject* obj);

// 标志位
int nobject_set_flag(NObject* obj, NObjectFlag flag);
int nobject_clear_flag(NObject* obj, NObjectFlag flag);
bool nobject_has_flag(NObject* obj, NObjectFlag flag);

// 统计
int nobject_get_stats(NObjectStats* stats);
```

## 4. 使用示例

```c
// 创建对象
NObject obj;
nobject_init(&obj, my_vtable, "MyClass");

// 增加引用
nobject_retain(&obj);

// 调用虚函数
nobject_call_virtual(&obj, 0, arg1, arg2);

// 释放引用
nobject_release(&obj);
```

## 5. 实现细节
- 引用计数使用原子操作
- 虚函数表指针调用
- RTTI基于类名
