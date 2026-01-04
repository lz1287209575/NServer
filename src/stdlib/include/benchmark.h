/**
 * @file benchmark.h
 * @brief 性能测试工具。
 */

#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "common.h"
#include "stopwatch.h"
#include "error_codes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 性能测试指标类型。
 */
typedef enum {
    BENCHMARK_METRIC_TIME_MS = 0,                // 时间（毫秒）
    BENCHMARK_METRIC_TIME_US = 1,                 // 时间（微秒）
    BENCHMARK_METRIC_TIME_NS = 2,                 // 时间（纳秒）
    BENCHMARK_METRIC_MEMORY_BYTES = 3,            // 内存使用（字节）
    BENCHMARK_METRIC_OPERATIONS_PER_SECOND = 4,   // 每秒操作数
    BENCHMARK_METRIC_THROUGHPUT_MBPS = 5          // 吞吐量（MB/s）
} benchmark_metric_t;

/**
 * @brief 性能测试结果结构体。
 */
typedef struct {
    const char* name;                // 测试名称
    benchmark_metric_t metric;       // 指标类型
    uint64_t value;                  // 测量值
    uint64_t iterations;              // 迭代次数
    double average;                  // 平均值
    double min_value;                // 最小值
    double max_value;                // 最大值
    double standard_deviation;        // 标准差
} benchmark_result_t;

/**
 * @brief 性能测试套件不透明结构体。
 */
typedef struct benchmark_suite benchmark_suite_t;

/**
 * @brief 性能测试函数指针类型。
 *
 * @param user_data 用户自定义数据。
 * @param result 测试结果指针。
 */
typedef void (*benchmark_func_t)(void* user_data, benchmark_result_t* result);

/**
 * @brief 创建性能测试套件。
 *
 * @param name 套件名称。
 * @return benchmark_suite_t* 套件指针，失败返回 NULL。
 */
NSERVER_API benchmark_suite_t* benchmark_suite_create(const char* name);

/**
 * @brief 销毁性能测试套件。
 *
 * @param suite 套件指针。
 */
NSERVER_API void benchmark_suite_destroy(benchmark_suite_t* suite);

/**
 * @brief 向测试套件添加测试用例。
 *
 * @param suite 套件指针。
 * @param test_name 测试名称。
 * @param func 测试函数。
 * @param user_data 用户自定义数据。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_suite_add_test(benchmark_suite_t* suite,
                                                   const char* test_name,
                                                   benchmark_func_t func,
                                                   void* user_data);

/**
 * @brief 运行测试套件。
 *
 * @param suite 套件指针。
 * @param iterations 每个测试的迭代次数。
 * @param output_file 输出文件路径（可为 NULL）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_suite_run(benchmark_suite_t* suite,
                                              uint64_t iterations,
                                              const char* output_file);

/**
 * @brief 运行单个测试。
 *
 * @param test_name 测试名称。
 * @param func 测试函数。
 * @param user_data 用户自定义数据。
 * @param iterations 迭代次数。
 * @param result 测试结果指针。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_suite_run_single(const char* test_name,
                                                     benchmark_func_t func,
                                                     void* user_data,
                                                     uint64_t iterations,
                                                     benchmark_result_t* result);

/**
 * @brief 打印测试结果。
 *
 * @param result 测试结果指针。
 */
NSERVER_API void benchmark_result_print(const benchmark_result_t* result);

/**
 * @brief 将测试结果转换为 JSON 格式。
 *
 * @param result 测试结果指针。
 * @param buffer 输出缓冲区。
 * @param buffer_size 缓冲区大小。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_result_to_json(const benchmark_result_t* result,
                                                   char* buffer,
                                                   size_t buffer_size);

/**
 * @brief 获取内存使用情况。
 *
 * @param current_usage 当前内存使用量（字节）。
 * @param peak_usage 峰值内存使用量（字节）。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_memory_usage(uint64_t* current_usage,
                                                 uint64_t* peak_usage);

/**
 * @brief 获取 CPU 使用率。
 *
 * @param usage_percent CPU 使用率百分比。
 * @return NServerError 错误代码。
 */
NSERVER_API NServerError benchmark_cpu_usage(double* usage_percent);

/**
 * @brief 创建秒表。
 *
 * @return stopwatch_t* 秒表指针，失败返回 NULL。
 */
NSERVER_API stopwatch_t* benchmark_create_stopwatch(void);

/**
 * @brief 销毁秒表。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void benchmark_destroy_stopwatch(stopwatch_t* sw);

/**
 * @brief 开始计时。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void benchmark_start_timing(stopwatch_t* sw);

/**
 * @brief 停止计时。
 *
 * @param sw 秒表指针。
 */
NSERVER_API void benchmark_stop_timing(stopwatch_t* sw);

/**
 * @brief 获取经过的时间（毫秒）。
 *
 * @param sw 秒表指针。
 * @return uint64_t 经过的时间（毫秒）。
 */
NSERVER_API uint64_t benchmark_get_elapsed_ms(const stopwatch_t* sw);

/**
 * @brief 获取经过的时间（微秒）。
 *
 * @param sw 秒表指针。
 * @return uint64_t 经过的时间（微秒）。
 */
NSERVER_API uint64_t benchmark_get_elapsed_us(const stopwatch_t* sw);

/**
 * @brief 获取经过的时间（纳秒）。
 *
 * @param sw 秒表指针。
 * @return uint64_t 经过的时间（纳秒）。
 */
NSERVER_API uint64_t benchmark_get_elapsed_ns(const stopwatch_t* sw);

#ifdef __cplusplus
}
#endif

#endif
