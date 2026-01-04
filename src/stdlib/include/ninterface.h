/**
 * @file ninterface.h
 * @brief 接口模块，提供接口支持。
 */

#ifndef NINTERFACE_H
#define NINTERFACE_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 接口虚表结构体。
 */
typedef struct ninterface_vtable {
    void* methods[32];
} ninterface_vtable_t;

/**
 * @brief 接口结构体。
 */
typedef struct ninterface {
    const ninterface_vtable_t* vtable;
    const char* type_name;
} ninterface_t;

/**
 * @brief 创建接口。
 *
 * @param type_name 类型名称。
 * @return ninterface_t* 接口指针，失败返回NULL。
 */
NSERVER_API ninterface_t* ninterface_create(const char* type_name);

/**
 * @brief 销毁接口。
 *
 * @param iface 接口指针。
 */
NSERVER_API void ninterface_destroy(ninterface_t* iface);

/**
 * @brief 虚函数调用。
 *
 * @param iface 接口指针。
 * @param method_index 方法索引。
 * @param ... 参数。
 * @return void* 返回值。
 */
NSERVER_API void* ninterface_call(const ninterface_t* iface, int method_index, ...);

#ifdef __cplusplus
}
#endif

#endif
