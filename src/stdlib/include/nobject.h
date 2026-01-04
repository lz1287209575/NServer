/**
 * @file nobject.h
 * @brief 对象模块，提供对象支持。
 */

#ifndef NOBJECT_H
#define NOBJECT_H

#include "common.h"
#include "ninterface.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 对象结构体。
 */
typedef struct nobject {
    const char* type_name;
    void* vtable;
    atomic_int_t ref_count;
} nobject_t;

/**
 * @brief 创建对象。
 *
 * @param type_name 类型名称。
 * @return nobject_t* 对象指针，失败返回NULL。
 */
NSERVER_API nobject_t* nobject_create(const char* type_name);

/**
 * @brief 销毁对象。
 *
 * @param obj 对象指针。
 */
NSERVER_API void nobject_destroy(nobject_t* obj);

/**
 * @brief 增加引用计数。
 *
 * @param obj 对象指针。
 */
NSERVER_API void nobject_ref(nobject_t* obj);

/**
 * @brief 减少引用计数。
 *
 * @param obj 对象指针。
 */
NSERVER_API void nobject_unref(nobject_t* obj);

/**
 * @brief 获取引用计数。
 *
 * @param obj 对象指针。
 * @return int32_t 引用计数。
 */
NSERVER_API int32_t nobject_get_ref_count(const nobject_t* obj);

/**
 * @brief 获取类型名称。
 *
 * @param obj 对象指针。
 * @return const char* 类型名称。
 */
NSERVER_API const char* nobject_get_type_name(const nobject_t* obj);

#ifdef __cplusplus
}
#endif

#endif
