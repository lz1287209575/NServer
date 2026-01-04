# 代码设计规范

## 概述

本文档定义了游戏服务器框架的代码设计规范，基于项目宪法的核心原则制定。所有代码必须严格遵守本规范以确保代码质量、可维护性和跨平台兼容性。

**技术标准**：
- 语言标准: C20 (ISO/IEC 9899:2024)
- 编译器支持: GCC 10+, Clang 10+, MSVC 2022+

## 1. 代码组织原则

### 1.1 四层架构强制分层

代码必须按照四层架构组织，严格的单向依赖：

```
Business Layer (业务层)
    ↓
Core Business Layer (核心业务层)
    ↓
Engine Layer (引擎层)
    ↓
Standard Library Layer (标准库层)
```

**规则**：
- 每层只能依赖下层，禁止循环依赖
- 上层代码不得直接访问下层内部实现
- 跨层调用必须通过定义的公共接口

### 1.2 目录结构

```
src/
├── stdlib/              # Standard Library Layer
│   ├── include/         # 公共头文件
│   └── src/             # 实现文件
├── engine/              # Engine Layer
│   ├── include/
│   ├── src/
│   └── protocols/       # 协议定义 + 测试接口
├── core/                # Core Business Layer
│   ├── include/
│   └── src/
└── business/            # Business Layer
    ├── include/
    └── src/
        └── scripts/     # 脚本绑定
```

## 2. 命名约定

### 2.1 文件命名

- **头文件**: `*.h` (小写，下划线分隔)
  - 示例: `async_network.h`, `protocol_codec.h`
  
- **源文件**: `*.c` (小写，下划线分隔)
  - 示例: `async_network.c`, `protocol_codec.c`

### 2.2 类型命名

- **结构体**: `PascalCase` + `_t` 后缀
  ```c
  typedef struct Session {
      uint64_t session_id;
      uint32_t conn_id;
      // ...
  } Session_t;
  ```

- **枚举**: `PascalCase` + `_t` 后缀
  ```c
  typedef enum LogLevel {
      LOG_LEVEL_DEBUG,
      LOG_LEVEL_INFO,
      LOG_LEVEL_WARN,
      LOG_LEVEL_ERROR
  } LogLevel_t;
  ```

### 2.3 函数命名

所有函数统一使用 `snake_case`：

- **公共函数**: `snake_case`
  ```c
  Session_t* create_session(uint64_t conn_id, uint64_t player_id);
  void close_session(uint64_t session_id);
  ```

- **内部函数**: `static` + `snake_case`
  ```c
  static void internal_helper_function(void);
  ```

### 2.4 变量命名

- **局部变量**: `snake_case`
  ```c
  uint32_t conn_id;
  uint8_t* buffer;
  ```

- **成员变量**: `snake_case`
  ```c
  struct Session {
      uint64_t session_id;
      uint32_t conn_id;
  };
  ```

- **常量**: `UPPER_SNAKE_CASE`
  ```c
  #define MAX_CONNECTIONS 10000
  #define DEFAULT_PORT 8080
  ```

### 2.5 宏命名

- **功能宏**: `UPPER_SNAKE_CASE`
  ```c
  #define SAFE_FREE(ptr) do { if (ptr) { free(ptr); (ptr) = NULL; } } while (0)
  ```

- **条件宏**: `UPPER_SNAKE_CASE`
  ```c
  #ifdef _WIN32
  #elif defined(__linux__)
  #elif defined(__APPLE__)
  #endif
  ```

## 3. 编码风格

### 3.1 缩进与格式

- **缩进**: 4个空格（禁止使用Tab）
- **每行最大长度**: 100字符
- **大括号风格**: K&R风格
  ```c
if (condition) {
    do_something();
} else {
    do_something_else();
}
  ```

### 3.2 代码结构规则

- **禁止 goto**: 不允许在任何地方使用 goto 语句
- **禁止嵌套过深**: 控制流嵌套层级不超过4层
- **函数长度**: 单个函数不超过100行（特殊情况除外）

### 3.3 空格使用

- **函数调用**: `function(arg1, arg2)`
- **关键字后**: `if (condition)`, `while (condition)`
- **运算符周围**: `a = b + c;`, `if (a < b)`
- **逗号后**: `function(a, b, c)`

### 3.3 注释规范

- **文件头注释**:
  ```c
  /**
   * @file async_network.h
   * @brief 异步网络层核心接口定义
   * 
   * 本文件定义了ASIO风格的异步网络接口，提供非阻塞的连接管理、
   * 消息收发功能，符合宪法原则III：自研异步网络层
   * 
   * @author NServer Team
   * @date 2026-01-02
   */
  ```

- **函数注释**:
  ```c
  /**
   * @brief 启动异步网络服务器
   * 
   * @param host 监听地址 (NULL表示0.0.0.0)
   * @param port 监听端口
   * @return int 成功返回0，失败返回错误码
   */
  int start_server(const char* host, uint16_t port);
  ```

- **复杂逻辑注释**:
  ```c
// 遍历所有连接，超时的关闭连接
for (size_t i = 0; i < connection_count; ++i) {
    if (is_timeout(&connections[i])) {
        close_connection(connections[i].id);
    }
}
  ```

## 4. 内存管理规范

### 4.1 内存分配

- **禁止**: 直接使用 `malloc`/`free`，必须通过 `BufferPool` 管理
- **推荐**: 使用缓冲池获取和释放内存
  ```c
Buffer_t* buf = buffer_pool_acquire(size);
// ... 使用 buffer ...
buffer_pool_release(buf);
  ```

### 4.2 防止内存泄漏

- 每次分配必须对应释放
- 使用 `RAII` 风格的资源管理
- 在函数退出路径释放所有资源
- **禁止使用 goto 语句**

```c
int process_message(Buffer_t* msg) {
    Response_t* resp = NULL;
    Session_t* session = NULL;
    int ret = -1;

    session = get_session(msg->conn_id);
    if (!session) {
        return -1;
    }

    resp = create_response(msg);
    if (!resp) {
        return -1;
    }

    // ... 处理逻辑 ...

    ret = 0;
    free_response(resp);
    return ret;
}
```

### 4.3 指针安全

- 使用前检查指针有效性
- 使用 `const` 修饰不变指针
- 避免悬空指针

```c
void processBuffer(const uint8_t* buffer, size_t size) {
    if (!buffer || size == 0) {
        log_error("Invalid buffer");
        return;
    }
    
    // ... 处理 buffer ...
}
```

## 5. 错误处理规范

### 5.1 错误码定义

```c
typedef enum ErrorCode {
    ERROR_SUCCESS = 0,
    ERROR_INVALID_PARAM = -1,
    ERROR_OUT_OF_MEMORY = -2,
    ERROR_NETWORK_FAILED = -3,
    ERROR_TIMEOUT = -4
} ErrorCode_t;
```

### 5.2 错误处理模式

```c
int function_with_error_handling(void) {
    int ret = ERROR_SUCCESS;

    ret = step1();
    if (ret != ERROR_SUCCESS) {
        log_error("step1 failed: %d", ret);
        return ret;
    }

    ret = step2();
    if (ret != ERROR_SUCCESS) {
        log_error("step2 failed: %d", ret);
        cleanup_step1();
        return ret;
    }

    return ERROR_SUCCESS;
}
```

### 5.3 日志记录

- 所有错误必须记录日志
- 日志级别: `DEBUG`/`INFO`/`WARN`/`ERROR`
- 日志必须包含上下文信息

```c
log_info("Connection established: conn_id=%u, ip=%s", conn_id, ip_str);
log_error("Send failed: conn_id=%u, error=%d", conn_id, error_code);
```

## 6. 跨平台兼容性

### 6.1 平台抽象

所有平台相关代码必须在 `Platform` 模块中抽象：

```c
// src/stdlib/include/platform.h

typedef struct {
    uint64_t total_memory;
    uint64_t free_memory;
} MemoryInfo_t;

MemoryInfo_t platform_get_memory_info(void);
uint64_t platform_get_current_time(void);
void platform_sleep(uint32_t milliseconds);
```

### 6.2 编译器兼容

- 使用标准C20特性
- 避免编译器扩展
- 使用宏处理差异：

```c
#ifdef _WIN32
    #define THREAD_LOCAL __declspec(thread)
#elif defined(__GNUC__)
    #define THREAD_LOCAL __thread
#else
    #error "Unsupported compiler"
#endif
```

### 6.3 头文件保护

C20优先使用 `#pragma once`：

```c
#pragma once

// ... 内容 ...
```

如果为了兼容性，可以使用传统宏保护：

```c
#ifndef MODULE_NAME_H
#define MODULE_NAME_H

// ... 内容 ...

#endif // MODULE_NAME_H
```

### 6.4 C20特性使用

推荐使用的C20特性：

- **`#pragma once`**: 头文件包含保护（首选）
- **`[[nodiscard]]`**: 标记不应忽略返回值的函数
- **`const` 初始化**: 使用 `const` 修饰常量
- **`_Static_assert`**: 编译时断言
- **`_Generic`**: 类型泛型选择（C11，C20保留）

```c
// [[nodiscard]] 示例
[[nodiscard]] int create_connection(const char* host, uint16_t port);

// _Static_assert 示例
_Static_assert(sizeof(uint64_t) == 8, "uint64_t must be 8 bytes");

// const 初始化
const uint32_t MAX_CONNECTIONS = 10000;
```

## 7. 协议与测试接口

### 7.1 协议定义

所有协议必须在 `src/engine/protocols/` 目录中定义：

```c
// src/engine/protocols/login_protocol.h

typedef struct LoginRequest {
    uint32_t protocol_id;  // 必须是第一个字段
    uint64_t player_id;
    char username[32];
    char password[64];
} LoginRequest_t;
```

### 7.2 协议测试接口

每个协议必须暴露测试接口（符合宪法 IV）：

```c
// 协议编解码器
ProtocolCodec_t* create_protocol_codec(uint32_t protocol_id);

// 测试接口
Buffer_t* encode_test_message(const Message_t* msg);
Message_t* decode_test_buffer(const Buffer_t* buf);
```

### 7.3 协议测试工具

在 `tests/protocol/` 中提供无客户端测试工具：

```c
// tests/protocol/test_login.c

void test_login_protocol(void) {
    LoginRequest_t req;
    fill_login_request(&req);
    
    // 测试编码
    Buffer_t* encoded = encode_test_message((Message_t*)&req);
    assert(encoded != NULL);
    
    // 测试解码
    Message_t* decoded = decode_test_buffer(encoded);
    assert(decoded != NULL);
    
    // 验证数据一致性
    assert(memcmp(&req, decoded, sizeof(req)) == 0);
    
    free_message(decoded);
    free_buffer(encoded);
}
```

## 8. 脚本语言支持

### 8.1 脚本引擎抽象

```c
// src/business/include/script_engine.h

typedef enum ScriptLanguage {
    SCRIPT_LANG_LUA,
    SCRIPT_LANG_PYTHON,
    SCRIPT_LANG_JS
} ScriptLanguage_t;

typedef struct ScriptEngine {
    ScriptLanguage_t language;
    void* context;

    void (*load_script)(struct ScriptEngine* self, const char* path);
    void (*execute_function)(struct ScriptEngine* self, const char* name, ...);
} ScriptEngine_t;
```

### 8.2 脚本绑定

每种脚本语言实现独立的绑定：

```c
// src/business/src/scripts/lua_binding.c
ScriptEngine_t* create_lua_binding(void);

// src/business/src/scripts/python_binding.c
ScriptEngine_t* create_python_binding(void);

// src/business/src/scripts/js_binding.c
ScriptEngine_t* create_js_binding(void);
```

## 9. 性能规范

### 9.1 异步编程

- 所有网络I/O必须异步
- 使用 `EventLoop` 驱动异步操作
- 避免阻塞调用

```c
// 错误示例（阻塞）
send(connection->fd, buffer, size, 0);

// 正确示例（异步）
async_network_send_async(conn_id, buffer, callback);
```

### 9.2 缓冲区管理

- 复用缓冲区，避免频繁分配
- 使用对象池管理连接、会话等对象
- 预分配固定大小缓冲区

### 9.3 算法复杂度

- 时间复杂度不超过 O(n log n)
- 空间复杂度不超过 O(n)
- 避免不必要的拷贝

## 10. 测试规范

### 10.1 单元测试

```c
// tests/unit/test_buffer_pool.c

void test_buffer_pool_acquire_release(void) {
    BufferPool_t* pool = create_buffer_pool();
    
    Buffer_t* buf1 = buffer_pool_acquire(1024);
    assert(buf1 != NULL);
    
    buffer_pool_release(buf1);
    
    Buffer_t* buf2 = buffer_pool_acquire(1024);
    assert(buf2 != NULL);
    // 验证复用
    assert(buf2 == buf1);
    
    destroy_buffer_pool(pool);
}
```

### 10.2 集成测试

```c
// tests/integration/test_session_lifecycle.c

void test_session_full_lifecycle(void) {
    // 创建连接
    uint64_t conn_id = create_connection("127.0.0.1", 8080);
    assert(conn_id != 0);
    
    // 创建会话
    Session_t* session = create_session(conn_id, 1001);
    assert(session != NULL);
    
    // 发送消息
    send_message(session->session_id, "Hello");
    
    // 关闭会话
    close_session(session->session_id);
    
    // 关闭连接
    close_connection(conn_id);
}
```

## 11. 构建规范

### 11.1 CMake配置

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.15)
project(NServer C)

set(C_STANDARD 20)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 四层架构
add_subdirectory(src/stdlib)
add_subdirectory(src/engine)
add_subdirectory(src/core)
add_subdirectory(src/business)

# 测试
enable_testing()
add_subdirectory(tests)
```

### 11.2 编译选项

- 警告级别: `-Wall -Wextra -Werror`
- 优化: `-O2` (Release), `-g` (Debug)
- 平台检测

## 12. 代码审查检查清单

提交代码前必须通过以下检查：

- [ ] 遵循四层架构，无循环依赖
- [ ] 所有函数都有完整注释
- [ ] 无内存泄漏风险
- [ ] 错误处理完整
- [ ] 日志记录适当
- [ ] 跨平台兼容性已验证
- [ ] 单元测试通过
- [ ] 代码格式符合规范
- [ ] 无硬编码的路径或端口
- [ ] 协议测试接口已暴露

## 附录

### A. 示例：完整模块实现

```c
/**
 * @file session_manager.c
 * @brief 会话管理器实现
 * 
 * 负责管理所有客户端会话，提供创建、查询、关闭等功能。
 * 属于核心业务层。
 */

#include "session_manager.h"
#include <stdlib.h>
#include <string.h>

#define MAX_SESSIONS 10000

typedef struct SessionManager {
    Session_t sessions[MAX_SESSIONS];
    uint32_t session_count;
    Mutex_t mutex;
} SessionManager_t;

static SessionManager_t g_session_manager;

int session_manager_init(void) {
    memset(&g_session_manager, 0, sizeof(SessionManager_t));
    mutex_init(&g_session_manager.mutex);
    return 0;
}

Session_t* create_session(uint64_t conn_id, uint64_t player_id) {
    mutex_lock(&g_session_manager.mutex);
    
    if (g_session_manager.session_count >= MAX_SESSIONS) {
        mutex_unlock(&g_session_manager.mutex);
        log_error("Session limit reached");
        return NULL;
    }
    
    Session_t* session = &g_session_manager.sessions[g_session_manager.session_count++];
    session->session_id = generate_session_id();
    session->conn_id = conn_id;
    session->player_id = player_id;
    session->state = SESSION_ACTIVE;
    
    mutex_unlock(&g_session_manager.mutex);
    
    log_info("Session created: session_id=%lu, conn_id=%lu",
            session->session_id, conn_id);
    
    return session;
}

Session_t* get_session(uint64_t session_id) {
    mutex_lock(&g_session_manager.mutex);
    
    for (uint32_t i = 0; i < g_session_manager.session_count; ++i) {
        if (g_session_manager.sessions[i].session_id == session_id) {
            mutex_unlock(&g_session_manager.mutex);
            return &g_session_manager.sessions[i];
        }
    }
    
    mutex_unlock(&g_session_manager.mutex);
    
    log_error("Session not found: session_id=%lu", session_id);
    return NULL;
}

void close_session(uint64_t session_id) {
    mutex_lock(&g_session_manager.mutex);
    
    for (uint32_t i = 0; i < g_session_manager.session_count; ++i) {
        if (g_session_manager.sessions[i].session_id == session_id) {
            g_session_manager.sessions[i].state = SESSION_CLOSED;
            
            log_info("Session closed: session_id=%lu", session_id);
            break;
        }
    }
    
    mutex_unlock(&g_session_manager.mutex);
}
```

### B. 参考资源

- C20标准文档 (ISO/IEC 9899:2024)
- ASIO异步编程模式
- 项目宪法 (`.specify/memory/constitution.md`)
