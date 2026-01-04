/**
 * @file logger.h
 * @brief 日志模块，提供日志记录功能。
 */

#ifndef LOGGER_H
#define LOGGER_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 日志级别枚举。
 */
typedef enum log_level {
    LOG_LEVEL_TRACE,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_FATAL
} log_level_t;

/**
 * @brief 初始化日志系统。
 *
 * @param log_file 日志文件路径，NULL表示仅输出到控制台。
 * @param level 日志级别。
 * @return int 成功返回0，失败返回-1。
 */
NSERVER_API int logger_init(const char* log_file, log_level_t level);

/**
 * @brief 关闭日志系统。
 */
NSERVER_API void logger_shutdown(void);

/**
 * @brief 设置日志级别。
 *
 * @param level 日志级别。
 */
NSERVER_API void logger_set_level(log_level_t level);

/**
 * @brief 获取日志级别。
 *
 * @return log_level_t 日志级别。
 */
NSERVER_API log_level_t logger_get_level(void);

/**
 * @brief 记录日志。
 *
 * @param level 日志级别。
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_log(log_level_t level, const char* format, ...);

/**
 * @brief 记录Trace日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_trace(const char* format, ...);

/**
 * @brief 记录Debug日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_debug(const char* format, ...);

/**
 * @brief 记录Info日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_info(const char* format, ...);

/**
 * @brief 记录Warn日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_warn(const char* format, ...);

/**
 * @brief 记录Error日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_error(const char* format, ...);

/**
 * @brief 记录Fatal日志。
 *
 * @param format 格式化字符串。
 * @param ... 参数。
 */
NSERVER_API void logger_fatal(const char* format, ...);

#ifdef __cplusplus
}
#endif

#endif
