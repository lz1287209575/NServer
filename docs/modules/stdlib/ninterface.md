# NInterface 模块设计文档

## 1. 模块概述

### 1.1 基本信息
- **模块名称**: NInterface（接口定义）
- **模块层次**: Standard Library Layer（标准库层）
- **依赖模块**: 
  - NClass（类定义）
  - MemoryAllocator（内存分配器）

### 1.2 设计目标
- 提供C语言的接口定义机制
- 支持接口继承
- 支持多接口实现
- 提供接口契约检查
- 支持鸭子类型

### 1.3 核心功能
- 定义和注册接口
- 检查类是否实现接口
- 接口方法调用
- 接口查询

## 2. 数据结构设计

```c
typedef struct InterfaceMethod {
    char* method_name;
    void* method_ptr;
    size_t signature_hash;
} InterfaceMethod;

typedef struct NInterface {
    char* interface_name;
    InterfaceMethod* methods;
    int method_count;
    struct NInterface** parent_interfaces;
    int parent_count;
    bool is_valid;
} NInterface;

typedef struct InterfaceRegistry {
    HashMap* interface_map;
    HashMap* class_interfaces;  // Class ─▶ Implemented Interfaces
    mutex_t mutex;
} InterfaceRegistry;
```

## 3. 核心接口设计

```c
// 接口定义和注册
int ninterface_define(const char* interface_name, NInterface** out_interface);
int ninterface_register(NInterface* interface);
int ninterface_add_method(NInterface* interface, const char* method_name, void* method_ptr);
int ninterface_inherit(NInterface* child, NInterface* parent);

// 类实现接口
int ninterface_implememt_by_class(const char* class_name, const char* interface_name);
int ninterface_check_implementation(NClass* cls, NInterface* interface);

// 接口查询
NInterface* ninterface_get(const char* interface_name);
bool ninterface_class_implements(NClass* cls, const char* interface_name);
void* ninterface_call_method(NObject* obj, const char* interface_name, 
                               const char* method_name, ...);
```

## 4. 使用示例

```c
// 定义接口
NInterface* renderable;
ninterface_define("Renderable", &renderable);
ninterface_add_method(renderable, "render", render_method_ptr);
ninterface_register(renderable);

// 类实现接口
nclass_define("Sprite", sizeof(Sprite), NULL, &sprite_class);
ninterface_implememt_by_class("Sprite", "Renderable");

// 检查实现
if (ninterface_class_implements(sprite_class, "Renderable")) {
    // 调用接口方法
    ninterface_call_method(sprite, "Renderable", "render");
}
```

## 5. 实现细节
- HashMap注册接口
- 方法签名哈希验证
- 多接口支持
