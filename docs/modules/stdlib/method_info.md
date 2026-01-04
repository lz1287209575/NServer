# MethodInfo 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: MethodInfo（方法信息）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - TypeInfo（类型信息）
  - FieldInfo（字段信息）
  - MemoryAllocator（内存分配器）

### 1.2 设计目标
- 提供方法元信息
- 支持方法属性查询
- 支持方法访问控制
- 支持方法重载
- 提供方法调用

### 1.3 核心功能
- 创建和销毁方法信息
- 方法参数管理
- 方法调用
- 方法验证
- 方法查询

## 2. 数据结构设计

```c
typedef enum MethodAccess {
    METHOD_ACCESS_PUBLIC,
    METHOD_ACCESS_PROTECTED,
    METHOD_ACCESS_PRIVATE
} MethodAccess;

typedef enum MethodFlag {
    METHOD_FLAG_NONE = 0,
    METHOD_FLAG_STATIC = 1 << 0,
    METHOD_FLAG_VIRTUAL = 1 << 1,
    METHOD_FLAG_OVERRIDE = 1 << 2,
    METHOD_FLAG_CONST = 1 << 3,
    METHOD_FLAG_NO_RETURN = 1 << 4
} MethodFlag;

typedef struct ParameterInfo {
    char* param_name;
    TypeInfo* param_type;
    size_t offset;
    bool has_default;
    void* default_value;
} ParameterInfo;

typedef struct MethodInfo {
    char* method_name;
    TypeInfo* return_type;
    ParameterInfo** parameters;
    int param_count;
    TypeInfo* class_type;     // 所属类
    void* method_ptr;          // 函数指针
    size_t signature_hash;
    MethodAccess access;
    int flags;
    char* description;
} MethodInfo;
```

## 3. 核心接口设计

```c
// 创建和销毁
int method_info_create(MethodInfo** info, const char* name, 
                        TypeInfo* return_type, const char* class_name);
int method_info_destroy(MethodInfo* info);

// 参数管理
int method_info_add_parameter(MethodInfo* info, const char* name,
                                TypeInfo* type, bool has_default, void* default_value);
ParameterInfo* method_info_get_parameter(MethodInfo* info, int index);
ParameterInfo* method_info_get_parameter_by_name(MethodInfo* info, const char* name);

// 方法属性
int method_info_set_access(MethodInfo* info, MethodAccess access);
int method_info_set_flag(MethodInfo* info, MethodFlag flag);
int method_info_set_virtual(MethodInfo* info, void* vtable_method);
int method_info_set_description(MethodInfo* info, const char* desc);

// 方法调用
int method_info_call(MethodInfo* info, void* instance,
                      void** args, int arg_count, void* result);
int method_info_call_variadic(MethodInfo* info, void* instance, void* result, ...);

// 方法查询
const char* method_info_get_name(MethodInfo* info);
TypeInfo* method_info_get_return_type(MethodInfo* info);
int method_info_get_param_count(MethodInfo* info);
MethodAccess method_info_get_access(MethodInfo* info);
int method_info_get_flags(MethodInfo* info);

// 方法验证
bool method_info_validate_args(MethodInfo* info, void** args, int arg_count);
bool method_info_is_virtual(MethodInfo* info);
bool method_info_is_static(MethodInfo* info);
```

## 4. 使用示例

```c
// 创建方法信息
MethodInfo* method;
method_info_create(&method, "doSomething", int_type, "MyClass");

// 添加参数
method_info_add_parameter(method, "arg1", int_type, false, NULL);
method_info_add_parameter(method, "arg2", string_type, false, NULL);

// 设置属性
method_info_set_access(method, METHOD_ACCESS_PUBLIC);
method_info_set_flag(method, METHOD_FLAG_VIRTUAL);

// 调用方法
void* args[] = {&arg1, &arg2};
int result;
method_info_call(method, instance, args, 2, &result);
```

## 5. 实现细节
- 参数顺序存储
- 签名哈希计算
- 虚函数表调用
