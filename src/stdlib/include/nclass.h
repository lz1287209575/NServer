#ifndef N_CLASS_H
#define N_CLASS_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 构造函数指针类型。
 *
 * @param instance 实例指针。
 * @param args 构造参数。
 */
typedef void (*constructor_func_t)(void* instance, void* args);

/**
 * @brief 析构函数指针类型。
 *
 * @param instance 实例指针。
 */
typedef void (*destructor_func_t)(void* instance);

/**
 * @brief NClass 结构体。
 *
 * 定义了类的元数据，包括名称、大小、父类、虚函数表等。
 */
typedef struct NClass {
    char* class_name;                   // 类名称
    size_t class_size;                   // 类大小
    struct NClass* parent_class;         // 父类指针
    void* vtable;                        // 虚函数表
    constructor_func_t constructor;     // 构造函数
    destructor_func_t destructor;       // 析构函数
    void* (*create_instance)(struct NClass* cls);  // 创建实例函数
    int (*instanceof)(struct NClass* cls, const char* class_name);  // 类型判断函数
    void (*destroy_instance)(void* instance);     // 销毁实例函数
    bool is_abstract;                     // 是否为抽象类
    bool is_final;                        // 是否为 final 类（不可继承）
} NClass;

/**
 * @brief NClassRegistry 结构体。
 *
 * 类注册表，用于管理所有注册的类。
 */
typedef struct NClassRegistry {
    void* class_map;                      // 类映射（HashMap）
    void* mutex;                           // 互斥锁（Mutex）
} NClassRegistry;

/**
 * @brief 定义类。
 *
 * @param class_name 类名称。
 * @param class_size 类大小。
 * @param parent_class 父类指针。
 * @param out_class 输出类指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int nclass_define(const char* class_name, size_t class_size, 
                  NClass* parent_class, NClass** out_class);

/**
 * @brief 注册类到注册表。
 *
 * @param cls 要注册的类。
 * @return int 成功返回 0，失败返回非 0。
 */
int nclass_register(NClass* cls);

/**
 * @brief 从注册表注销类。
 *
 * @param class_name 类名称。
 * @return int 成功返回 0，失败返回非 0。
 */
int nclass_unregister(const char* class_name);

/**
 * @brief 根据名称获取类。
 *
 * @param class_name 类名称。
 * @return NClass* 类指针，未找到返回 NULL。
 */
NClass* nclass_get(const char* class_name);

/**
 * @brief 检查类是否已注册。
 *
 * @param class_name 类名称。
 * @return bool 如果存在返回 true，否则返回 false。
 */
bool nclass_exists(const char* class_name);

/**
 * @brief 创建类的实例。
 *
 * @param class_name 类名称。
 * @param args 构造参数。
 * @return void* 实例指针，失败返回 NULL。
 */
void* nclass_create_instance(const char* class_name, void* args);

/**
 * @brief 销毁类的实例。
 *
 * @param instance 实例指针。
 */
void nclass_destroy_instance(void* instance);

/**
 * @brief 检查是否为子类关系。
 *
 * @param child 子类指针。
 * @param parent 父类指针。
 * @return bool 如果 child 是 parent 的子类返回 true，否则返回 false。
 */
bool nclass_is_subclass(NClass* child, NClass* parent);

/**
 * @brief 检查实例是否为指定类的实例。
 *
 * @param obj 对象实例。
 * @param class_name 类名称。
 * @return bool 如果是实例返回 true，否则返回 false。
 */
bool nclass_is_instance_of(void* obj, const char* class_name);

/**
 * @brief 向类添加方法。
 *
 * @param cls 类指针。
 * @param method_name 方法名称。
 * @param method 方法函数指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int nclass_add_method(NClass* cls, const char* method_name, void* method);

/**
 * @brief 获取类的方法。
 *
 * @param cls 类指针。
 * @param method_name 方法名称。
 * @return void* 方法函数指针，未找到返回 NULL。
 */
void* nclass_get_method(NClass* cls, const char* method_name);

/**
 * @brief 调用实例方法。
 *
 * @param obj 对象实例。
 * @param method_name 方法名称。
 * @param ... 方法参数（可变参数）。
 */
void nclass_call_method(void* obj, const char* method_name, ...);

/**
 * @brief 获取类名称。
 *
 * @param cls 类指针。
 * @return const char* 类名称。
 */
const char* nclass_get_name(NClass* cls);

/**
 * @brief 获取类大小。
 *
 * @param cls 类指针。
 * @return size_t 类大小。
 */
size_t nclass_get_size(NClass* cls);

/**
 * @brief 获取父类。
 *
 * @param cls 类指针。
 * @return NClass* 父类指针，无父类返回 NULL。
 */
NClass* nclass_get_parent(NClass* cls);

#ifdef __cplusplus
}
#endif

#endif