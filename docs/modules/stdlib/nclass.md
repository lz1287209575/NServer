# NClass 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: NClass（类定义）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - NObject（对象基类）
  - MemoryAllocator（内存分配器）
  - VirtualTable（虚函数表）

### 1.2 设计目标
- 提供C语言的类定义机制
- 支持继承和多态
- 支持类注册和查找
- 支持类构造和析构
- 提供RTTI

### 1.3 核心功能
- 定义和注册类
- 创建类实例
- 类继承
- 方法调用
- 类查询

## 2. 数据结构设计

```c
typedef void (*constructor_func_t)(void* instance, void* args);
typedef void (*destructor_func_t)(void* instance);

typedef struct NClass {
    char* class_name;
    size_t class_size;
    struct NClass* parent_class;
    void* vtable;
    constructor_func_t constructor;
    destructor_func_t destructor;
    NObject* (*create_instance)(struct NClass* cls);
    int (*instanceof)(struct NClass* cls, const char* class_name);
    void (*destroy_instance)(NObject* instance);
    bool is_abstract;
    bool is_final;
} NClass;

typedef struct NClassRegistry {
    HashMap* class_map;
    mutex_t mutex;
} NClassRegistry;
```

## 3. 核心接口设计

```c
// 类定义和注册
int nclass_define(const char* class_name, size_t class_size, 
                   NClass* parent_class, NClass** out_class);
int nclass_register(NClass* cls);
int nclass_unregister(const char* class_name);

// 类操作
NClass* nclass_get(const char* class_name);
bool nclass_exists(const char* class_name);
NObject* nclass_create_instance(const char* class_name, void* args);
void nclass_destroy_instance(NObject* instance);

// 继承
bool nclass_is_subclass(NClass* child, NClass* parent);
bool nclass_is_instance_of(NObject* obj, const char* class_name);

// 方法
int nclass_add_method(NClass* cls, const char* method_name, void* method);
void* nclass_get_method(NClass* cls, const char* method_name);
void* nclass_call_method(NObject* obj, const char* method_name, ...);

// 反射
const char* nclass_get_name(NClass* cls);
size_t nclass_get_size(NClass* cls);
NClass* nclass_get_parent(NClass* cls);
```

## 4. 使用示例

```c
// 定义类
NClass* my_class;
nclass_define("MyClass", sizeof(MyObject), NULL, &my_class);
nclass_register(my_class);

// 创建实例
NObject* obj = nclass_create_instance("MyClass", NULL);

// 调用方法
nclass_call_method(obj, "doSomething", arg1, arg2);

// 销毁
nclass_destroy_instance(obj);
```

## 5. 实现细节
- 使用HashMap注册类
- 虚函数表实现多态
- 类名查找RTTI
