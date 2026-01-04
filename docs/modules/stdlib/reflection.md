# Reflection 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: Reflection（反射系统）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - NClass（类定义）
  - TypeInfo（类型信息）
  - FieldInfo（字段信息）
  - MethodInfo（方法信息）
  - HashMap（哈希表）

### 1.2 设计目标
- 提供完整的反射系统
- 支持运行时类型信息查询
- 支持动态方法调用
- 支持字段读写
- 支持类型转换

### 1.3 核心功能
- 类型信息注册和查询
- 动态创建对象
- 动态方法调用
- 字段读写
- 类型转换

## 2. 数据结构设计

```c
typedef struct Reflection {
    HashMap* type_registry;    // 类型名 → TypeInfo
    HashMap* class_registry;   // 类名 → NClass
    mutex_t mutex;
    bool is_initialized;
} Reflection;

typedef struct ReflectionStats {
    int type_count;
    int class_count;
    int field_count;
    int method_count;
    int64_t total_calls;
    int64_t total_creates;
} ReflectionStats;
```

## 3. 核心接口设计

```c
// 初始化和清理
int reflection_init();
int reflection_cleanup();

// 类型注册
int reflection_register_type(TypeInfo* type_info);
int reflection_unregister_type(const char* type_name);

// 类型查询
TypeInfo* reflection_get_type(const char* type_name);
bool reflection_type_exists(const char* type_name);
TypeInfo** reflection_get_all_types(int* count);

// 对象创建
void* reflection_create_instance(const char* type_name);
int reflection_destroy_instance(void* instance, const char* type_name);

// 动态调用
int reflection_call_method(void* instance, const char* type_name, 
                             const char* method_name, void* result, ...);

// 字段操作
int reflection_get_field(void* instance, const char* type_name,
                          const char* field_name, void* value);
int reflection_set_field(void* instance, const char* type_name,
                          const char* field_name, void* value);

// 类型转换
int reflection_convert_value(void* src, const char* src_type,
                               void* dst, const char* dst_type);

// 统计
int reflection_get_stats(ReflectionStats* stats);
```

## 4. 使用示例

```c
// 初始化反射系统
reflection_init();

// 获取类型信息
TypeInfo* type_info = reflection_get_type("MyClass");

// 创建对象
void* instance = reflection_create_instance("MyClass");

// 调用方法
int result;
reflection_call_method(instance, "MyClass", "doSomething", &result, arg1, arg2);

// 读写字段
int value;
reflection_get_field(instance, "MyClass", "myField", &value);
reflection_set_field(instance, "MyClass", "myField", &new_value);

// 销毁对象
reflection_destroy_instance(instance, "MyClass");
```

## 5. 实现细节
- 使用HashMap存储类型信息
- 类型注册时建立索引
- 动态调用通过函数指针
