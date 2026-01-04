# VirtualTable 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: VirtualTable（虚函数表）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - MemoryAllocator（内存分配器）
  - NClass（类定义）
- **被依赖模块**: 
  - NObject（对象基类）
  - 所有使用多态的类

### 1.2 设计目标
- 提供C语言的虚函数表实现
- 支持动态方法绑定
- 支持方法重写
- 提供高效的虚函数调用
- 支持多继承

### 1.3 核心功能
- 创建和销毁虚函数表
- 添加虚方法
- 重写父类方法
- 查找和调用虚方法
- 虚函数表继承

## 2. 数据结构设计

```c
typedef struct VirtualMethod {
    char* method_name;
    void* method_ptr;
    size_t signature_hash;
    int vtable_index;
} VirtualMethod;

typedef struct VirtualTable {
    char* class_name;
    VirtualMethod** methods;
    int method_count;
    int capacity;
    VirtualTable* parent_vtable;
    HashMap* method_map;
    bool is_complete;
} VirtualTable;

typedef struct VTableStats {
    int method_count;
    int inherited_count;
    int overridden_count;
    int total_size_bytes;
} VTableStats;
```

## 3. 核心接口设计

```c
// 虚函数表创建和销毁
int vtable_create(VirtualTable** vtable, const char* class_name);
int vtable_destroy(VirtualTable* vtable);
int vtable_inherit(VirtualTable* child, VirtualTable* parent);

// 方法管理
int vtable_add_method(VirtualTable* vtable, const char* method_name, 
                       void* method_ptr, size_t signature_hash);
int vtable_override_method(VirtualTable* vtable, const char* method_name,
                            void* method_ptr);
int vtable_remove_method(VirtualTable* vtable, const char* method_name);

// 方法查询和调用
void* vtable_find_method(VirtualTable* vtable, const char* method_name);
void* vtable_find_method_vcall(VirtualTable* vtable, const char* method_name);
int vtable_call_virtual(VirtualTable* vtable, const char* method_name, void* result, ...);

// 虚函数表信息
const char* vtable_get_class_name(VirtualTable* vtable);
int vtable_get_method_count(VirtualTable* vtable);
VirtualTable* vtable_get_parent(VirtualTable* vtable);
bool vtable_has_method(VirtualTable* vtable, const char* method_name);

// 统计
int vtable_get_stats(VirtualTable* vtable, VTableStats* stats);
```

## 4. 使用示例

```c
// 创建虚函数表
VirtualTable* vtable;
vtable_create(&vtable, "MyClass");

// 添加方法
vtable_add_method(vtable, "draw", my_draw_method, 0x12345678);
vtable_add_method(vtable, "update", my_update_method, 0x87654321);

// 继承父类虚函数表
VirtualTable* parent_vtable = /* 父类虚函数表 */;
VirtualTable* child_vtable;
vtable_create(&child_vtable, "ChildClass");
vtable_inherit(child_vtable, parent_vtable);

// 重写方法
vtable_override_method(child_vtable, "draw", child_draw_method);

// 调用虚方法
void* method = vtable_find_method(vtable, "draw");
((void (*)(void*))method)(obj);

vtable_destroy(vtable);
```

## 5. 实现细节
- HashMap存储方法名到索引的映射
- 线性数组存储方法指针
- 继承时复制父类方法
- 方法签名哈希验证
