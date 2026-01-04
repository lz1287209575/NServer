/**
 * @file stopwatch.h
 * @brief 秒表，用于高精度计时。
 */

#ifndef STOPWATCH_H
#define STOPWATCH_H

#include "common.h"
#include "platform.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 秒表结构体。
 *
 * 用于高精度计时，支持分段计时。
 */
typedef struct {
    int64_t start_time_ns;    // 开始时间（纳秒）
    int64_t elapsed_ns;       // 经过时间（纳秒）
    bool is_running;         // 是否正在运行
    bool is_paused;         // 是否已暂停
    char name[64];          // 秒表名称
    int64_t split_count;      // 分段数量
} Stopwatch_t;

/**
 * @brief 计时圈结构体。
 *
 * 用于存储分段计时结果。
 */
typedef struct {
    int64_t lap_time_ns;    // 该圈经过时间（纳秒）
    int64_t total_time_ns;   // 总经过时间（纳秒）
    int64_t total_time_ms;   // 总经过时间（毫秒）
} StopwatchLap;

/**
 * @brief 创建秒表。
 *
 * @param name 秒表名称。
 * @return Stopwatch_t* 秒表指针，失败返回 NULL。
 */
NSERVER_API Stopwatch_t* stopwatch_create(const char* name);

/**
 * @brief 销毁秒表。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void stopwatch_destroy(Stopwatch_t* sw);

/**
 * @brief 开始计时。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void stopwatch_start(Stopwatch_t* sw);

/**
 * @brief 暂停计时。
 *
 * @param sw 秒表指针。
 * @return int 成功返回 0，暂停失败返回非 0。
 */
NSERVER_API int stopwatch_pause(Stopwatch_t* sw);

/**
 * @brief 恢复计时。
 *
 * @param sw 秒表指针。
 * @return int 成功返回 0，恢复失败返回非 0。
 */
NSERVER_API int stopwatch_resume(Stopwatch_t* sw);

/**
 * @brief 停止计时并获取总时间。
 *
 * @param sw 秒表指针。
 * @return int 成功返回 0，失败返回非 0。
 */
NSERVER_API int stopwatch_stop(Stopwatch_t* sw);

/**
 * @brief 重置秒表。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void stopwatch_reset(Stopwatch_t* sw);

/**
 * @brief 获取经过的时间（纳秒）。
 *
 * @param sw 秒表指针。
 *return int64_t 经过的时间（纳秒）。
 */
NSERVER_API int64_t stopwatch_get_elapsed_ns(Stopwatch_t* sw);

/**
 * @brief 获取经过的时间（毫秒）。
 *
 * @param sw 秒表指针。
 *return double 经过的时间（毫秒）。
 */
NSERVER_API double stopwatch_get_elapsed_ms(Stopwatch_t* sw);

/**
 * @brief 开始新的一圈计时。
 *
 * @param sw 秒表指针。
 * @return StopwatchLap 计时圈数据。
 */
NSERVER_API StopwatchLap stopwatch_lap(Stopwatch_t* sw);

/**
 * @brief 获取所有圈的计时信息。
 *
 * @param sw 秒表指针。
 *param laps 计时圈数组指针。
 * @param max_count 最大计数。
 * @return int 实际获取的圈数。
 */
NSERVER_API int stopwatch_get_laps(Stopwatch_t* sw, StopwatchLap* laps, int max_count);

/**
 * @brief 检查秒表是否正在运行。
 *
 * @param sw 秒表指针。
 * @return bool 如果正在运行返回 true，否则返回 false。
 */
NSERVER_API bool stopwatch_is_running(Stopwatch_t* sw);

/**
 * @brief 检查秒表是否已暂停。
 *
 * @param sw 秒表指针。
 * @return bool 如果已暂停返回 true，否则返回 false。
 */
NSERVER_API bool stopwatch_is_paused(Stopwatch_t* sw);

#ifdef __cplusplus
}
#endif

#endif