# TypeInfo 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: TypeInfo（类型信息）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - MemoryAllocator（内存分配器）
  - HashMap（哈希表）

### 1.2 设计目标
- 提供运行时类型信息
- 支持类型属性查询
- 支持类型继承
- 支持类型比较
- 提供类型转换

### 1.3 核心功能
- 创建和销毁类型信息
- 添加字段和方法信息
- 类型查询和比较
- 类型继承关系
- 类型大小和对齐

## 2. 数据结构设计

```c
typedef enum TypeKind {
    TYPE_KIND_PRIMITIVE,    // 基础类型
    TYPE_KIND_STRUCT,       // 结构体
    TYPE_KIND_CLASS,        // 类
    TYPE_KIND_INTERFACE,    // 接口
    TYPE_KIND_ENUM,         // 枚举
    TYPE_KIND_ARRAY,        // 数组
    TYPE_KIND_POINTER,      // 指针
    TYPE_KIND_FUNCTION      // 函数
} TypeKind;

typedef enum TypeModifier {
    TYPE_MODIFIER_NONE = 0,
    TYPE_MODIFIER_CONST = 1 << 0,
    TYPE_MODIFIER_VOLATILE = 1 << 1,
    TYPE_MODIFIER_UNSIGNED = 1 << 2,
    TYPE_MODIFIER_SIGNED = 1 << 3
} TypeModifier;

typedef struct TypeInfo {
    char* type_name;
    TypeKind kind;
    size_t size;
    size_t alignment;
    TypeInfo* base_type;     // 基础类型（数组元素、指针目标等）
    TypeInfo** parent_types;  // 父类型
    int parent_count;
    FieldInfo** fields;
    int field_count;
    MethodInfo** methods;
    int method_count;
    int modifiers;
    bool is_abstract;
    bool is_final;
    bool is_primitive;
} TypeInfo;
```

## 3. 核心接口设计

```c
// 创建和销毁
int type_info_create(TypeInfo** info, const char* type_name, 
                       TypeKind kind, size_t size, size_t alignment);
int type_info_destroy(TypeInfo* info);

// 类型属性
int type_info_add_parent(TypeInfo* info, TypeInfo* parent);
int type_info_add_modifier(TypeInfo* info, TypeModifier modifier);
bool type_info_has_modifier(TypeInfo* info, TypeModifier modifier);

// 字段和方法
int type_info_add_field(TypeInfo* info, FieldInfo* field);
int type_info_add_method(TypeInfo* info, MethodInfo* method);
FieldInfo* type_info_get_field(TypeInfo* info, const char* field_name);
MethodInfo* type_info_get_method(TypeInfo* info, const char* method_name);

// 类型查询
size_t type_info_get_size(TypeInfo* info);
size_t type_info_get_alignment(TypeInfo* info);
bool type_info_is_kind(TypeInfo* info, TypeKind kind);
bool type_info_is_compatible(TypeInfo* a, TypeInfo* b);

// 继承
bool type_info_is_child_of(TypeInfo* child, TypeInfo* parent);
bool type_info_is_parent_of(TypeInfo* parent, TypeInfo* child);
```

## 4. 使用示例

```c
// 创建类型信息
TypeInfo* my_type;
type_info_create(&my_type, "MyStruct", TYPE_KIND_STRUCT, 
                   sizeof(MyStruct), 8);

// 添加父类型
type_info_add_parent(my_type, base_type);

// 添加字段
FieldInfo* field = create_field_info("myField", TYPE_KIND_PRIMITIVE, 
                                   sizeof(int), 0);
type_info_add_field(my_type, field);

// 查询
size_t size = type_info_get_size(my_type);
FieldInfo* f = type_info_get_field(my_type, "myField");
```

## 5. 实现细节
- 使用动态数组存储字段和方法
- 类型名查找RTTI
- 递归检查继承关系
