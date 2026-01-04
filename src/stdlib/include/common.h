#ifndef COMMON_H
#define COMMON_H

#ifdef _WIN32
#define NSERVER_EXPORT __declspec(dllexport)
#define NSERVER_IMPORT __declspec(dllimport)
#else
#define NSERVER_EXPORT __attribute__((visibility("default")))
#define NSERVER_IMPORT
#endif

#ifdef NSERVER_BUILD_SHARED
#define NSERVER_API NSERVER_EXPORT
#else
#define NSERVER_API
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NSERVER_VERSION "1.0.0"
#define NSERVER_VERSION_MAJOR 1
#define NSERVER_VERSION_MINOR 0
#define NSERVER_VERSION_PATCH 0

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define CLAMP(val, min_val, max_val) MIN(MAX(val, min_val), max_val)

#define UNUSED(x) (void)(x)

#ifdef __cplusplus
}
#endif

#endif
