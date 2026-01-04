# FieldInfo 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: FieldInfo（字段信息）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - TypeInfo（类型信息）
  - MemoryAllocator（内存分配器）

### 1.2 设计目标
- 提供字段元信息
- 支持字段属性查询
- 支持字段访问控制
- 支持字段序列化
- 提供字段验证

### 1.3 核心功能
- 创建和销毁字段信息
- 字段读写
- 字段验证
- 字段序列化
- 字段查询

## 2. 数据结构设计

```c
typedef enum FieldAccess {
    FIELD_ACCESS_PUBLIC,
    FIELD_ACCESS_PROTECTED,
    FIELD_ACCESS_PRIVATE
} FieldAccess;

typedef enum FieldFlag {
    FIELD_FLAG_NONE = 0,
    FIELD_FLAG_STATIC = 1 << 0,
    FIELD_FLAG_CONST = 1 << 1,
    FIELD_FLAG_VOLATILE = 1 << 2,
    FIELD_FLAG_READ_ONLY = 1 << 3
} FieldFlag;

typedef struct FieldInfo {
    char* field_name;
    TypeInfo* field_type;
    size_t offset;
    size_t size;
    FieldAccess access;
    int flags;
    void* default_value;
    bool (*validator)(void* value);
    char* description;
} FieldInfo;
```

## 3. 核心接口设计

```c
// 创建和销毁
int field_info_create(FieldInfo** info, const char* name, TypeInfo* type,
                       size_t offset, size_t size);
int field_info_destroy(FieldInfo* info);

// 字段属性
int field_info_set_access(FieldInfo* info, FieldAccess access);
int field_info_set_flag(FieldInfo* info, FieldFlag flag);
int field_info_set_validator(FieldInfo* info, bool (*validator)(void*));
int field_info_set_default(FieldInfo* info, void* value);
int field_info_set_description(FieldInfo* info, const char* desc);

// 字段读写
int field_info_get(void* instance, FieldInfo* info, void* value);
int field_info_set(void* instance, FieldInfo* info, void* value);

// 字段查询
const char* field_info_get_name(FieldInfo* info);
TypeInfo* field_info_get_type(FieldInfo* info);
size_t field_info_get_offset(FieldInfo* info);
size_t field_info_get_size(FieldInfo* info);
FieldAccess field_info_get_access(FieldInfo* info);
int field_info_get_flags(FieldInfo* info);

// 字段验证
bool field_info_validate(FieldInfo* info, void* value);

// 字段序列化
int field_info_serialize(FieldInfo* info, void* value, char* buffer, size_t size);
int field_info_deserialize(FieldInfo* info, const char* buffer, void* value);
```

## 4. 使用示例

```c
// 创建字段信息
FieldInfo* field;
field_info_create(&field, "myField", int_type, 0, sizeof(int));
field_info_set_access(field, FIELD_ACCESS_PUBLIC);
field_info_set_flag(field, FIELD_FLAG_NONE);

// 字段读写
int value = 42;
field_info_set(&instance, field, &value);

field_info_get(&instance, field, &result);

// 验证
if (field_info_validate(field, &new_value)) {
    field_info_set(&instance, field, &new_value);
}
```

## 5. 实现细节
- 偏移量计算基于结构体布局
- 访问控制检查
- 验证器函数调用
