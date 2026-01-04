# ProtocolTestInterface 模块设计文档

## 1. 模块概述

**模块名称**：ProtocolTestInterface
**所属层级**：Engine Layer
**文件路径**：`src/engine/include/protocol_test_interface.h`, `src/engine/src/protocol_test_interface.c`
**职责**：提供协议测试接口，支持无客户端测试

### 1.1 设计目标

- 无客户端测试：独立测试协议
- 自动化测试：支持自动化测试框架
- 代码生成：生成测试代码
- 覆盖率：覆盖所有协议
- 易于使用：简洁的测试API

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 测试接口创建 | 创建协议测试接口 |
| 测试用例管理 | 管理测试用例 |
| 测试执行 | 执行测试用例 |
| 测试报告 | 生成测试报告 |
| Mock数据 | 生成Mock数据 |

## 2. 数据结构设计

### 2.1 测试用例

```c
typedef enum TestCaseResult {
    TEST_RESULT_PASS,          // 通过
    TEST_RESULT_FAIL,          // 失败
    TEST_RESULT_ERROR,         // 错误
    TEST_RESULT_TIMEOUT        // 超时
} TestCaseResult_t;

typedef struct TestCase {
    char test_id[64];           // 测试用例ID
    char name[128];            // 测试用例名称
    char description[512];    // 描述

    // 测试数据
    void* input_data;          // 输入数据
    size_t input_size;         // 输入大小

    // 预期输出
    void* expected_data;       // 预期输出数据
    size_t expected_size;      // 预期输出大小

    // 测试结果
    TestCaseResult_t result;   // 测试结果
    char error_message[512];   // 错误消息

    // 超时配置
    uint32_t timeout_ms;       // 超时时间（毫秒）
    uint64_t execution_time_us;  // 执行时间（微秒）

    // 自定义验证函数
    int (*validate)(void* actual_data, size_t actual_size,
                     void* expected_data, size_t expected_size);
} TestCase_t;
```

### 2.2 测试套件

```c
typedef struct TestSuite {
    char suite_id[64];           // 测试套件ID
    char name[128];            // 测试套件名称
    char description[512];    // 描述

    // 测试用例
    ArrayList_t* test_cases;    // 测试用例列表

    // 统计信息
    uint64_t total_cases;      // 总用例数
    uint64_t passed_cases;     // 通过用例数
    uint64_t failed_cases;     // 失败用例数
    uint64_t error_cases;      // 错误用例数

    uint64_t total_time_us;      // 总执行时间
} TestSuite_t;
```

### 2.3 协议测试接口

```c
typedef struct ProtocolTestInterface {
    char protocol_id[64];       // 协议ID

    // ProtocolCodec引用
    void* codec;                // ProtocolCodec_t*

    // 测试套件
    HashMap_t* test_suites;    // 测试套件哈希表（suite_id -> TestSuite_t*）

    // Mock数据生成器
    void* mock_generator;       // Mock数据生成器

    // 测试报告
    char* report_path;          // 测试报告路径

    volatile bool initialized;
    Mutex_t mutex;
} ProtocolTestInterface_t;
```

### 2.4 Mock数据生成器

```c
typedef void* (*MockDataGenerator)(size_t* size);
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建协议测试接口
ProtocolTestInterface_t* protocol_test_interface_create(const char* protocol_id,
                                                    void* codec);

// 销毁协议测试接口
void protocol_test_interface_destroy(ProtocolTestInterface_t* interface);
```

### 3.2 测试用例管理

```c
// 添加测试用例
int protocol_test_add_test_case(ProtocolTestInterface_t* interface,
                                    const char* suite_id,
                                    const TestCase_t* test_case);

// 添加测试用例（简化版）
int protocol_test_add_test_case_simple(ProtocolTestInterface_t* interface,
                                           const char* suite_id,
                                           const char* test_id,
                                           const char* name,
                                           const void* input_data,
                                           size_t input_size,
                                           const void* expected_data,
                                           size_t expected_size);

// 移除测试用例
int protocol_test_remove_test_case(ProtocolTestInterface_t* interface,
                                      const char* suite_id,
                                      const char* test_id);

// 获取测试用例
TestCase_t* protocol_test_get_test_case(ProtocolTestInterface_t* interface,
                                            const char* suite_id,
                                            const char* test_id);
```

### 3.3 测试套件管理

```c
// 创建测试套件
TestSuite_t* protocol_test_create_suite(const char* suite_id,
                                       const char* name);

// 添加测试套件
int protocol_test_add_suite(ProtocolTestInterface_t* interface,
                               const TestSuite_t* suite);

// 移除测试套件
int protocol_test_remove_suite(ProtocolTestInterface_t* interface,
                                  const char* suite_id);

// 获取测试套件
TestSuite_t* protocol_test_get_suite(ProtocolTestInterface_t* interface,
                                         const char* suite_id);

// 获取所有测试套件
ArrayList_t* protocol_test_get_all_suites(
    ProtocolTestInterface_t* interface);
```

### 3.4 测试执行

```c
// 执行单个测试用例
int protocol_test_run_test_case(ProtocolTestInterface_t* interface,
                                const char* suite_id,
                                const char* test_id);

// 执行测试套件
int protocol_test_run_suite(ProtocolTestInterface_t* interface,
                             const char* suite_id);

// 执行所有测试
int protocol_test_run_all(ProtocolTestInterface_t* interface);

// 执行测试（超时）
int protocol_test_run_timeout(ProtocolTestInterface_t* interface,
                               const char* suite_id,
                               const char* test_id,
                               uint32_t timeout_ms);
```

### 3.5 Mock数据生成

```c
// 设置Mock数据生成器
int protocol_test_set_mock_generator(ProtocolTestInterface_t* interface,
                                       MockDataGenerator generator);

// 生成Mock数据
void* protocol_test_generate_mock_data(ProtocolTestInterface_t* interface,
                                      size_t* size);

// 生成多个Mock数据
ArrayList_t* protocol_test_generate_mock_batch(
    ProtocolTestInterface_t* interface,
    size_t count);
```

### 3.6 测试报告

```c
// 生成测试报告
int protocol_test_generate_report(ProtocolTestInterface_t* interface);

// 设置报告路径
int protocol_test_set_report_path(ProtocolTestInterface_t* interface,
                                   const char* path);

// 打印测试摘要
void protocol_test_print_summary(ProtocolTestInterface_t* interface);
```

### 3.7 编解码测试

```c
// 测试编码
int protocol_test_encode(ProtocolTestInterface_t* interface,
                           const void* data,
                           size_t data_size,
                           ByteBuffer_t* output);

// 测试解码
int protocol_test_decode(ProtocolTestInterface_t* interface,
                           const ByteBuffer_t* buffer,
                           void* output,
                           size_t output_size);

// 测试编解码往返
int protocol_test_roundtrip(ProtocolTestInterface_t* interface,
                              const void* data,
                              size_t data_size);
```

### 3.8 边界测试

```c
// 测试边界条件
int protocol_test_boundary(ProtocolTestInterface_t* interface);

// 测试空数据
int protocol_test_empty_data(ProtocolTestInterface_t* interface);

// 测试大数据
int protocol_test_large_data(ProtocolTestInterface_t* interface,
                              size_t data_size);

// 测试无效数据
int protocol_test_invalid_data(ProtocolTestInterface_t* interface);
```

## 4. 架构设计

### 4.1 ProtocolTestInterface架构

```
┌─────────────────────────────────────────┐
│     ProtocolTestInterface Module      │
├─────────────────────────────────────────┤
│  Test Suite Management                 │
│  - create/remove/add suite            │
│  - get suite(s)                       │
├─────────────────────────────────────────┤
│  Test Case Management                 │
│  - add/remove/get test case           │
│  - run test case/suite/all            │
├─────────────────────────────────────────┤
│  Test Execution                       │
│  - run (blocking/timeout）            │
│  - validate result                    │
├─────────────────────────────────────────┤
│  Mock Data Generator                   │
│  - generate mock data                 │
│  - generate mock batch                │
├─────────────────────────────────────────┤
│  Test Reporting                       │
│  - generate report                    │
│  - print summary                      │
├─────────────────────────────────────────┤
│  Codec Testing                        │
│  - encode/decode test                   │
│  - roundtrip test                      │
│  - boundary/edge test                │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
ProtocolCodec  MockGenerator
（编解码器）    （Mock数据）
```

### 4.2 测试执行流程

```
protocol_test_run_all(interface)
        │
        ├─> 遍历所有测试套件
        │     ├─> Test Suite 1
        │     │     ├─> Test Case 1
        │     │     │     ├─> Generate mock input
        │     │     │     ├─> Encode input
        │     │     │     ├─> Decode encoded
        │     │     │     ├─> Validate output
        │     │     │     └─> Record result
        │     │     │
        │     │     ├─> Test Case 2
        │     │     └─> ...
        │     │
        │     └─> ...
        │
        └─> Generate report
```

### 4.3 编解码测试流程

```
protocol_test_roundtrip(interface, data, size)
        │
        ├─> Encode data
        │     ├─> codec_encode(interface->codec, data, buffer)
        │     └─> Return encoded buffer
        │
        ├─> Decode buffer
        │     ├─> codec_decode(interface->codec, buffer, decoded)
        │     └─> Return decoded data
        │
        ├─> Compare
        │     ├─> memcmp(data, decoded, size) == 0?
        │     ├─> Yes ──> Pass
        │     └─> No ──> Fail
        │
        └─> Return result
```

## 5. 实现细节

### 5.1 创建协议测试接口

```c
ProtocolTestInterface_t* protocol_test_interface_create(const char* protocol_id,
                                                    void* codec) {
    ProtocolTestInterface_t* interface = malloc(sizeof(ProtocolTestInterface_t));
    if (!interface) return NULL;

    memset(interface, 0, sizeof(ProtocolTestInterface_t));

    // 保存协议ID和编解码器
    strncpy(interface->protocol_id, protocol_id, sizeof(interface->protocol_id));
    interface->codec = codec;

    // 创建测试套件哈希表
    interface->test_suites = hash_map_create();

    // 初始化互斥锁
    mutex_init(&interface->mutex);

    interface->initialized = true;

    return interface;
}
```

### 5.2 添加测试用例

```c
int protocol_test_add_test_case_simple(ProtocolTestInterface_t* interface,
                                           const char* suite_id,
                                           const char* test_id,
                                           const char* name,
                                           const void* input_data,
                                           size_t input_size,
                                           const void* expected_data,
                                           size_t expected_size) {
    if (!interface || !suite_id || !test_id) return -1;

    mutex_lock(&interface->mutex);

    // 获取或创建测试套件
    TestSuite_t* suite = hash_map_get(interface->test_suites, suite_id);
    if (!suite) {
        suite = protocol_test_create_suite(suite_id, name);
        if (!suite) {
            mutex_unlock(&interface->mutex);
            return -1;
        }

        hash_map_put(interface->test_suites, suite_id, suite);
    }

    // 创建测试用例
    TestCase_t* test_case = malloc(sizeof(TestCase_t));
    if (!test_case) {
        mutex_unlock(&interface->mutex);
        return -1;
    }

    memset(test_case, 0, sizeof(TestCase_t));

    // 初始化测试用例
    strncpy(test_case->test_id, test_id, sizeof(test_case->test_id));
    strncpy(test_case->name, name, sizeof(test_case->name));
    strncpy(test_case->description, "", sizeof(test_case->description));

    // 复制输入数据
    test_case->input_data = malloc(input_size);
    if (!test_case->input_data) {
        free(test_case);
        mutex_unlock(&interface->mutex);
        return -1;
    }
    memcpy(test_case->input_data, input_data, input_size);
    test_case->input_size = input_size;

    // 复制预期输出数据
    if (expected_data && expected_size > 0) {
        test_case->expected_data = malloc(expected_size);
        if (!test_case->expected_data) {
            free(test_case->input_data);
            free(test_case);
            mutex_unlock(&interface->mutex);
            return -1;
        }
        memcpy(test_case->expected_data, expected_data, expected_size);
        test_case->expected_size = expected_size;
    }

    test_case->result = TEST_RESULT_ERROR;
    test_case->timeout_ms = 5000;  // 默认5秒超时
    test_case->execution_time_us = 0;
    test_case->validate = NULL;

    // 添加到测试套件
    array_list_add(suite->test_cases, test_case);

    suite->total_cases++;

    mutex_unlock(&interface->mutex);

    return 0;
}
```

### 5.3 执行测试用例

```c
int protocol_test_run_test_case(ProtocolTestInterface_t* interface,
                                const char* suite_id,
                                const char* test_id) {
    if (!interface || !suite_id || !test_id) return -1;

    mutex_lock(&interface->mutex);

    // 获取测试用例
    TestSuite_t* suite = hash_map_get(interface->test_suites, suite_id);
    if (!suite) {
        mutex_unlock(&interface->mutex);
        return -1;
    }

    TestCase_t* test_case = NULL;
    for (size_t i = 0; i < array_list_size(suite->test_cases); i++) {
        TestCase_t* tc = (TestCase_t*)array_list_get(suite->test_cases, i);
        if (strcmp(tc->test_id, test_id) == 0) {
            test_case = tc;
            break;
        }
    }

    if (!test_case) {
        mutex_unlock(&interface->mutex);
        return -1;
    }

    uint64_t start_time = platform_get_current_time_us();

    // 编码测试
    ByteBuffer_t* encoded = byte_buffer_create();
    int encode_result = protocol_test_encode(interface,
                                                test_case->input_data,
                                                test_case->input_size,
                                                encoded);

    if (encode_result != 0) {
        test_case->result = TEST_RESULT_ERROR;
        snprintf(test_case->error_message, sizeof(test_case->error_message),
                "Encode failed: %d", encode_result);
        test_case->execution_time_us = platform_get_current_time_us() - start_time;
        suite->error_cases++;

        byte_buffer_destroy(encoded);
        mutex_unlock(&interface->mutex);
        return -1;
    }

    // 解码测试
    void* decoded = malloc(test_case->input_size);
    if (!decoded) {
        test_case->result = TEST_RESULT_ERROR;
        snprintf(test_case->error_message, sizeof(test_case->error_message),
                "Decode failed: out of memory");
        byte_buffer_destroy(encoded);
        mutex_unlock(&interface->mutex);
        return -1;
    }

    int decode_result = protocol_test_decode(interface,
                                                encoded,
                                                decoded,
                                                test_case->input_size);

    if (decode_result != 0) {
        test_case->result = TEST_RESULT_ERROR;
        snprintf(test_case->error_message, sizeof(test_case->error_message),
                "Decode failed: %d", decode_result);
        test_case->execution_time_us = platform_get_current_time_us() - start_time;
        free(decoded);
        byte_buffer_destroy(encoded);
        mutex_unlock(&interface->mutex);
        return -1;
    }

    byte_buffer_destroy(encoded);

    // 验证结果
    int validate_result;
    if (test_case->validate) {
        // 自定义验证
        validate_result = test_case->validate(decoded,
                                         test_case->input_size,
                                         test_case->expected_data,
                                         test_case->expected_size);
    } else {
        // 默认验证：比较内存
        validate_result = memcmp(test_case->input_data,
                                   decoded,
                                   test_case->input_size) == 0;
    }

    if (validate_result != 0) {
        test_case->result = TEST_RESULT_FAIL;
        strncpy(test_case->error_message,
                "Data mismatch", sizeof(test_case->error_message));
        suite->failed_cases++;
    } else {
        test_case->result = TEST_RESULT_PASS;
        suite->passed_cases++;
    }

    test_case->execution_time_us = platform_get_current_time_us() - start_time;

    free(decoded);

    mutex_unlock(&interface->mutex);

    return 0;
}
```

### 5.4 编解码测试

```c
int protocol_test_encode(ProtocolTestInterface_t* interface,
                           const void* data,
                           size_t data_size,
                           ByteBuffer_t* output) {
    if (!interface || !data || data_size == 0 || !output) return -1;

    // 创建消息对象
    Message_t* msg = message_create(0, (void*)data, data_size);

    // 编码消息
    int result = protocol_manager_encode((ProtocolManager_t*)interface->codec,
                                         msg,
                                         output);

    message_destroy(msg);

    return result;
}

int protocol_test_decode(ProtocolTestInterface_t* interface,
                           const ByteBuffer_t* buffer,
                           void* output,
                           size_t output_size) {
    if (!interface || !buffer || !output) return -1;

    // 创建消息对象
    Message_t* msg = message_create(0, NULL, 0);

    // 解码消息
    int result = protocol_manager_decode((ProtocolManager_t*)interface->codec,
                                         buffer,
                                         msg);

    if (result == 0 && msg->body && msg->body_size > 0) {
        // 复制数据
        if (msg->body_size <= output_size) {
            memcpy(output, msg->body, msg->body_size);
        } else {
            result = -1;  // 输出缓冲区太小
        }
    }

    message_destroy(msg);

    return result;
}
```

### 5.5 生成测试报告

```c
int protocol_test_generate_report(ProtocolTestInterface_t* interface) {
    if (!interface) return -1;

    FILE* report = stdout;  // 默认输出到stdout

    // 如果有报告路径，打开文件
    if (interface->report_path && interface->report_path[0] != '\0') {
        report = fopen(interface->report_path, "w");
        if (!report) {
            return -1;
        }
    }

    // 写入报告头
    fprintf(report, "Protocol Test Report\n");
    fprintf(report, "==================\n");
    fprintf(report, "Protocol ID: %s\n", interface->protocol_id);
    fprintf(report, "Generated: %s\n", platform_get_current_time_str());
    fprintf(report, "\n");

    // 遍历所有测试套件
    ArrayList_t* suites = protocol_test_get_all_suites(interface);
    for (size_t i = 0; i < array_list_size(suites); i++) {
        TestSuite_t* suite = (TestSuite_t*)array_list_get(suites, i);

        fprintf(report, "Test Suite: %s\n", suite->suite_id);
        fprintf(report, "Name: %s\n", suite->name);
        fprintf(report, "Total: %lu, Passed: %lu, Failed: %lu, Errors: %lu\n",
               suite->total_cases,
               suite->passed_cases,
               suite->failed_cases,
               suite->error_cases);
        fprintf(report, "\n");

        // 遍历测试用例
        for (size_t j = 0; j < array_list_size(suite->test_cases); j++) {
            TestCase_t* test_case = (TestCase_t*)array_list_get(suite->test_cases, j);

            fprintf(report, "  Test Case: %s\n", test_case->test_id);
            fprintf(report, "    Name: %s\n", test_case->name);
            fprintf(report, "    Result: ");

            switch (test_case->result) {
                case TEST_RESULT_PASS:
                    fprintf(report, "PASS\n");
                    break;
                case TEST_RESULT_FAIL:
                    fprintf(report, "FAIL\n");
                    fprintf(report, "    Error: %s\n", test_case->error_message);
                    break;
                case TEST_RESULT_ERROR:
                    fprintf(report, "ERROR\n");
                    fprintf(report, "    Error: %s\n", test_case->error_message);
                    break;
                case TEST_RESULT_TIMEOUT:
                    fprintf(report, "TIMEOUT\n");
                    break;
            }

            fprintf(report, "    Time: %lu us\n", test_case->execution_time_us);
            fprintf(report, "\n");
        }

        fprintf(report, "\n");
    }

    array_list_destroy(suites);

    // 如果打开文件，关闭它
    if (report != stdout) {
        fclose(report);
    }

    return 0;
}
```

## 6. 使用示例

### 6.1 创建测试用例

```c
#include "protocol_test_interface.h"

int main(void) {
    // 创建编解码器
    ProtocolManager_t* codec = protocol_manager_create();

    // 注册测试协议
    REGISTER_PROTOCOL(codec, 0x0001, "TestProtocol", 1,
                       encode_test, decode_test);

    // 创建协议测试接口
    ProtocolTestInterface_t* interface =
        protocol_test_interface_create("0x0001", codec);

    // 创建测试套件
    protocol_test_create_suite("suite1", "Basic Tests");

    // 添加测试用例1
    const char* input1 = "Hello World";
    protocol_test_add_test_case_simple(interface, "suite1", "test1",
                                      "Basic Test 1",
                                      input1, strlen(input1) + 1,
                                      input1, strlen(input1) + 1);

    // 添加测试用例2
    const char* input2 = "NServer Test";
    protocol_test_add_test_case_simple(interface, "suite1", "test2",
                                      "Basic Test 2",
                                      input2, strlen(input2) + 1,
                                      input2, strlen(input2) + 1);

    // 运行所有测试
    protocol_test_run_all(interface);

    // 打印测试摘要
    protocol_test_print_summary(interface);

    // 生成测试报告
    protocol_test_set_report_path(interface, "test_report.txt");
    protocol_test_generate_report(interface);

    // 销毁测试接口
    protocol_test_interface_destroy(interface);

    return 0;
}
```

### 6.2 边界测试

```c
int main(void) {
    // 创建协议测试接口
    ProtocolTestInterface_t* interface =
        protocol_test_interface_create("0x0001", codec);

    // 创建测试套件
    protocol_test_create_suite("boundary", "Boundary Tests");

    // 测试空数据
    const char* empty_data = "";
    protocol_test_add_test_case_simple(interface, "boundary", "empty",
                                      "Empty Data Test",
                                      empty_data, 0,
                                      empty_data, 0);

    // 测试大数据（1MB）
    void* large_data = malloc(1024 * 1024);
    memset(large_data, 'A', 1024 * 1024);
    protocol_test_add_test_case_simple(interface, "boundary", "large_1mb",
                                      "Large Data Test (1MB)",
                                      large_data, 1024 * 1024,
                                      large_data, 1024 * 1024);
    free(large_data);

    // 运行边界测试
    protocol_test_run_suite(interface, "boundary");

    // 打印测试摘要
    protocol_test_print_summary(interface);

    protocol_test_interface_destroy(interface);

    return 0;
}
```

### 6.3 Mock数据生成

```c
void* mock_data_generator(size_t* size) {
    // 生成随机大小的Mock数据
    *size = 100 + (rand() % 900);

    void* data = malloc(*size);
    for (size_t i = 0; i < *size; i++) {
        ((char*)data)[i] = 'A' + (i % 26);
    }

    return data;
}

int main(void) {
    // 创建协议测试接口
    ProtocolTestInterface_t* interface =
        protocol_test_interface_create("0x0001", codec);

    // 创建测试套件
    protocol_test_create_suite("mock", "Mock Data Tests");

    // 设置Mock数据生成器
    protocol_test_set_mock_generator(interface, mock_data_generator);

    // 生成多个Mock数据测试
    ArrayList_t* mock_data_batch =
        protocol_test_generate_mock_batch(interface, 10);

    for (size_t i = 0; i < array_list_size(mock_data_batch); i++) {
        void* mock_data = array_list_get(mock_data_batch, i);

        // 获取Mock数据大小
        size_t size = 0;
        char* data = (char*)mock_data_generator(&size);

        protocol_test_add_test_case_simple(interface, "mock",
                                              format("mock_%zu", i),
                                              format("Mock Data Test %zu", i),
                                              data, size,
                                              data, size);

        free(data);
    }

    array_list_destroy(mock_data_batch);

    // 运行Mock数据测试
    protocol_test_run_suite(interface, "mock");

    protocol_test_print_summary(interface);

    protocol_test_interface_destroy(interface);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 批量执行：批量执行测试用例
- 并行测试：支持并行测试
- 内存复用：复用缓冲区
- 快速验证： memcmp快速验证

### 7.2 性能考虑

- 编码性能：<100μs/测试用例
- 解码性能：<100μs/测试用例
- 测试执行：~1-10ms/测试用例
- 报告生成：<100ms（1000个测试用例）

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个接口一个锁
- 只读操作：读锁支持（可选）
- 并行测试：支持多线程执行

## 9. 测试策略

### 9.1 单元测试

```c
void test_protocol_test_interface_basic(void) {
    ProtocolTestInterface_t* interface =
        protocol_test_interface_create("0x0001", codec);

    // 添加简单测试用例
    protocol_test_add_test_case_simple(interface, "suite1", "test1",
                                      "Simple Test",
                                      "data", 5,
                                      "data", 5);

    // 运行测试
    protocol_test_run_test_case(interface, "suite1", "test1");

    // 获取测试结果
    TestCase_t* test_case = protocol_test_get_test_case(
        interface, "suite1", "test1");
    assert(test_case != NULL);
    assert(test_case->result == TEST_RESULT_PASS);

    protocol_test_interface_destroy(interface);
}
```

### 9.2 集成测试

```c
void test_protocol_test_interface_integration(void) {
    ProtocolTestInterface_t* interface =
        protocol_test_interface_create("0x0001", codec);

    // 创建测试套件
    protocol_test_create_suite("integration", "Integration Tests");

    // 添加多个测试用例
    protocol_test_add_test_case_simple(interface, "integration", "test1",
                                      "Integration Test 1",
                                      "data1", 6,
                                      "data1", 6);

    protocol_test_add_test_case_simple(interface, "integration", "test2",
                                      "Integration Test 2",
                                      "data2", 6,
                                      "data2", 6);

    // 运行测试套件
    protocol_test_run_suite(interface, "integration");

    // 验证所有测试通过
    TestSuite_t* suite = protocol_test_get_suite(interface, "integration");
    assert(suite != NULL);
    assert(suite->passed_cases == suite->total_cases);

    protocol_test_interface_destroy(interface);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 并行测试：多线程执行测试用例
- 性能测试：性能基准测试
- 覆盖率分析：代码覆盖率分析
- 自动生成：自动生成测试用例

### 10.2 性能优化

- 批量执行：批量执行优化
- 并行验证：并行验证结果
- 报告缓存：缓存测试结果
- Mock数据优化：更快的Mock数据生成
