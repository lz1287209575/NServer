/**
 * @file error_codes.h
 * @brief 错误码定义。
 */

#ifndef ERROR_CODES_H
#define ERROR_CODES_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 错误码枚举。
 */
typedef enum {
    NSERVER_OK = 0,                              // 操作成功
    NSERVER_ERROR = -1,                           // 通用错误
    NSERVER_ERROR_OUT_OF_MEMORY = -2,              // 内存不足
    NSERVER_ERROR_INVALID_ARGUMENT = -3,           // 无效参数
    NSERVER_ERROR_NOT_FOUND = -4,                 // 未找到
    NSERVER_ERROR_ALREADY_EXISTS = -5,             // 已存在
    NSERVER_ERROR_PERMISSION_DENIED = -6,          // 权限不足
    NSERVER_ERROR_TIMEOUT = -7,                   // 操作超时
    NSERVER_ERROR_CONNECTION_FAILED = -8,          // 连接失败
    NSERVER_ERROR_CONNECTION_CLOSED = -9,         // 连接已关闭
    NSERVER_ERROR_PROTOCOL_ERROR = -10,            // 协议错误
    NSERVER_ERROR_BUFFER_OVERFLOW = -11,           // 缓冲区溢出
    NSERVER_ERROR_BUFFER_UNDERFLOW = -12,          // 缓冲区下溢
    NSERVER_ERROR_IO = -13,                        // IO 错误
    NSERVER_ERROR_NETWORK = -14,                   // 网络错误
    NSERVER_ERROR_THREAD = -15,                   // 线程错误
    NSERVER_ERROR_LOCK = -16,                      // 锁错误
    NSERVER_ERROR_NOT_SUPPORTED = -17,             // 不支持的操作
    NSERVER_ERROR_NOT_IMPLEMENTED = -18,           // 未实现
    NSERVER_ERROR_STATE = -19,                    // 状态错误
    NSERVER_ERROR_INVALID_STATE = -21,            // 无效状态
    NSERVER_ERROR_CANCELLED = -22,                // 操作已取消
    NSERVER_ERROR_BUFFER_FULL = -23,              // 缓冲区已满
    NSERVER_ERROR_BUFFER_EMPTY = -24,             // 缓冲区为空
    NSERVER_ERROR_UNKNOWN = -20                    // 未知错误
} NServerError;

/**
 * @brief 获取错误码对应的字符串描述。
 *
 * @param error_code 错误码。
 * @return const char* 错误描述字符串。
 */
const char* nserver_error_string(int error_code);

#ifdef __cplusplus
}
#endif

#endif
