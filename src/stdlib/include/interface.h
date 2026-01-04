#ifndef N_INTERFACE_H
#define N_INTERFACE_H

#include "common.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 接口方法结构体。
 *
 * 定义接口方法的元数据，包括方法名、函数指针和签名哈希。
 */
typedef struct InterfaceMethod {
    char* method_name;      // 方法名称
    void* method_ptr;       // 方法函数指针
    size_t signature_hash;    // 方法签名哈希
} InterfaceMethod_t;

/**
 * @brief 接口结构体。
 *
 * 定义接口的元数据，包括接口名称、方法列表和父接口列表。
 */
typedef struct NInterface {
    char* interface_name;               // 接口名称
    InterfaceMethod_t* methods;            // 方法数组
    int method_count;                    // 方法数量
    struct NInterface** parent_interfaces; // 父接口列表
    int parent_count;                   // 父接口数量
    bool is_valid;                        // 是否有效
} NInterface_t;

/**
 * @brief 接口注册表结构体。
 *
 * 管理所有注册的接口和类-接口映射。
 */
typedef struct InterfaceRegistry {
    void* interface_map;               // 接口映射
    void* class_interfaces;            // 类-接口实现映射
    mutex_t* mutex;                     // 互斥锁
} InterfaceRegistry_t;

/**
 * @brief 定义接口。
 *
 * @param interface_name 接口名称。
 * @param out_interface 输出接口指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_define(const char* interface_name, NInterface_t** out_interface);

/**
 * @brief 注册接口。
 *
 * @param interface 接口指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_register(NInterface_t* interface);

/**
 * @brief 向接口添加方法。
 *
 * @param interface 接口指针。
 * @param method_name 方法名称。
 * @param method_ptr 方法函数指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_add_method(NInterface_t* interface, const char* method_name, void* method_ptr);

/**
 * @brief 接口继承。
 *
 * @param child 子接口指针。
 * @param parent 父接口指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_inherit(NInterface_t* child, NInterface_t* parent);

/**
 * @brief 检查类是否实现接口。
 *
 * @param class_name 类名称。
 * @param interface_name 接口名称。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_implememt_by_class(const char* class_name, const char* interface_name);

/**
 * @brief 检查类是否实现接口。
 *
 * @param cls 类指针。
 * @param interface 接口指针。
 * @return int 成功返回 0，失败返回非 0。
 */
int ninterface_check_implementation(NClass_t* cls, NInterface_t* interface);

/**
 * @brief 根据名称获取接口。
 *
 * @param interface_name 接口名称。
 * @return NInterface_t* 接口指针，未找到返回 NULL。
 */
NInterface_t* ninterface_get(const char* interface_name);

/**
 * @brief 检查类是否实现接口。
 *
 * @param cls 类指针。
 * @param interface_name 接口名称。
 * @return bool 如果实现返回 true，否则返回 false。
 */
bool ninterface_class_implements(NClass_t* cls, const char* interface_name);

/**
 * @brief 通过接口调用方法。
 *
 * @param obj 对象指针。
 * @param interface_name 接口名称。
 * @param method_name 方法名称。
 * @param ... 方法参数。
 */
void ninterface_call_method(void* obj, const char* interface_name, 
                                const char* method_name, ...);

#ifdef __cplusplus
}
#endif

#endif