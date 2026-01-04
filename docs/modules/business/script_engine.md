# ScriptEngine 模块设计文档

## 1. 模块 概述

**模块名称**：ScriptEngine  
**所属层级**：Business Layer  
**文件路径**：`src/business/include/script_engine.h`, `src/business/src/script_engine.c`  
**职责**：提供通用的脚本引擎抽象，支持多种脚本语言

### 1.1 设计目标

- 通用抽象：支持多种脚本语言（Lua、Python、JavaScript）
- 动态加载：运行时加载脚本文件
- 类型安全：强类型参数和返回值
- 性能优化：JIT编译（如可能）
- 线程安全：支持多线程执行

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 脚本引擎 | 加载和管理脚本引擎 |
| 脚本绑定 | 注册C函数到脚本环境 |
| 脚本执行 | 异步执行脚本函数 |
| 上下文管理 | 脚本执行上下文和状态 |
| 调试支持 | 脚本调试接口 |
| 错误处理 | 脚本错误捕获和报告 |

## 2. 数据结构设计

### 2.1 脚本语言类型

```c
typedef enum ScriptLanguage {
    SCRIPT_LANG_LUA,
    SCRIPT_LANG_PYTHON,
    SCRIPT_LANG_JAVASCRIPT
} ScriptLanguage_t;
```

### 2.2 脚本引擎

```c
typedef struct ScriptEngine {
    ScriptLanguage_t language;  // 脚本语言类型
    char* name;               // 脚本引擎名称
    void* engine_context;      // 引擎上下文（Lua_State*, PyObject*, etc）
    void* engine_config;       // 引擎配置
    
    // 脚本文件路径
    char script_root[512];      // 脚本根目录
    
    // 回调集合
    HashMap_t* callbacks;      // C函数回调表
    
    // 统计信息
    uint64_t scripts_loaded;     // 已加载脚本数
    uint64_t scripts_executed;   // 已执行函数数
    uint64_t execution_time_us;  // 总执行时间（微秒）
    
    volatile bool initialized;
    Mutex_t* mutex;
} ScriptEngine_t;
```

### 2.3 脚本函数

```c
typedef struct ScriptFunction {
    uint64_t func_id;         // 函数ID
    char* name;               // 函数名
    char* module_name;        // 模块名
    ScriptLanguage_t language;  // 脚本语言
    void* native_function;     // C函数指针
    
    // 参数信息
    const char* param_types;   // 参数类型描述（JSON）
    const char* return_type;   // 返回类型描述
    
    void* user_data;          // 用户数据
} ScriptFunction_t;
```

### 2.4 脚本上下文

```c
typedef struct ScriptContext {
    uint64_t context_id;      // 上下文ID
    ScriptEngine_t* engine;  // 所属引擎
    void* script_context;    // 脚本特定上下文（如Lua_State*）
    
    // 调用栈跟踪
    uint32_t call_depth;      // 调用深度
    char call_stack[64][128]; // 调用栈
    
    // 用户数据
    HashMap_t* user_data;      // 用户数据
    
    // 性能统计
    uint64_t start_time_us;    // 开始时间
    uint64_t execution_count; // 执行次数
} ScriptContext_t;
```

### 2.5 脚本参数

```c
typedef enum ScriptValueType {
    SCRIPT_VALUE_NULL,
    SCRIPT_VALUE_BOOL,
    SCRIPT_VALUE_NUMBER,
    SCRIPT_VALUE_STRING,
    SCRIPT_VALUE_TABLE,
    SCRIPT_VALUE_ARRAY
} ScriptValueType_t;

typedef struct ScriptValue {
    ScriptValueType_t type;
    
    union {
        bool boolean_value;
        double number_value;
        char* string_value;
        HashMap_t* table_value;
        ArrayList_t* array_value;
    } value;
} ScriptValue_t;
```

### 2.6 脚本结果

```c
typedef struct ScriptResult {
    bool success;              // 是否成功
    ScriptValue_t value;       // 返回值
    char* error_message;        // 错误消息
    uint64_t execution_time_us;  // 执行时间（微秒）
    
    // 调用信息
    uint32_t call_depth;      // 调用深度
    char call_stack[4096];     // 调用栈（JSON）
} ScriptResult_t;
```

## 3. 核心接口设计

### 3.1 引擎管理

```c
// 创建脚本引擎
ScriptEngine_t* script_engine_create(ScriptLanguage_t language);

// 创建脚本引擎（指定配置）
ScriptEngine_t* script_engine_create_with_config(
    ScriptLanguage_t language,
    const ScriptEngineConfig_t* config);

// 销毁脚本引擎
void script_engine_destroy(ScriptEngine_t* engine);

// 初始化脚本引擎
int script_engine_init(ScriptEngine_t* engine);

// 关闭脚本引擎
void script_engine_shutdown(Script_t* engine);

// 脚本引擎状态
bool script_engine_is_initialized(const ScriptEngine_t* engine);
```

### 3.2 脚本加载

```c
// 加载脚本文件
int script_engine_load_script(ScriptEngine_t* engine, const char* path);

// 加载脚本字符串
int script_engine_load_string(ScriptEngine_t* engine, const char* script);

// 卸载脚本
int script_engine_unload_script(Script_t* engine, const char* path);

// 重新加载脚本
int script_engine_reload_script(Script_t* engine, const char* path);

// 获取已加载脚本列表
ArrayList_t* script_engine_get_loaded_scripts(ScriptEngine_t* engine);
```

### 3.3 函数注册

```c
// 注册C函数到脚本环境
int script_engine_register_function(
    ScriptEngine_t* engine,
    const char* function_name,
    void (*native_function)(ScriptContext_t*, ScriptValue_t**, ScriptValue_t*),
    const char* param_types,
    const char* return_type);

// 注销C函数
int script_engine_unregister_function(ScriptEngine_t* engine,
                                     const char* function_name);

// 批量注册C函数
int script_engine_register_batch(ScriptEngine_t* engine,
                                 const char** function_names,
                                 void (**native_functions)(...));

// 检查函数是否已注册
bool script_engine_function_exists(Script_t* engine,
                                    const char* function_name);
```

### 3.4 脚本执行

```c
// 执行脚本函数（同步）
ScriptResult_t* script_engine_execute(
    ScriptEngine_t* engine,
    const char* function_name,
    const ScriptValue_t** args,
    uint32_t arg_count);

// 执行脚本函数（异步）
void script_engine_execute_async(
    ScriptEngine_t* engine,
    const char* function_name,
    const ScriptValue_t** args,
    uint32_t arg_count,
    void (*callback)(const ScriptResult_t* result, void* user_data),
    void* user_data);

// 取消异步执行
bool script_engine_cancel_async(ScriptEngine_t* engine, uint64_t async_id);

// 等待异步执行完成
ScriptResult_t* script_engine_wait_async(Script_t* engine, uint64_t async_id);
```

### 3.5 上下文管理

```c
// 创建执行上下文
ScriptContext_t* script_context_create(ScriptEngine_t* engine);

// 销毁执行上下文
void script_context_destroy(ScriptContext_t* context);

// 设置上下文用户数据
int script_context_set_user_data(ScriptContext_t* context,
                                      const char* key,
                                      const void* value);

// 获取上下文用户数据
void* script_context_get_user_data(ScriptContext_t* context,
                                    const char* key);

// 获取上下文统计
typedef struct ScriptContextStats {
    uint64_t context_id;
    uint32_t call_depth;
    uint64_t execution_count;
    uint64_t total_time_us;
    uint64_t avg_execution_time_us;
} ScriptContextStats_t;

ScriptContextStats_t script_context_get_stats(const ScriptContext_t* context);
```

### 3.6 调试支持

```c
// 启用调试模式
int script_engine_enable_debug(ScriptEngine_t* engine);

// 禁用调试模式
void script_engine_disable_debug(Script_t* engine);

// 设置调试回调
void script_engine_set_debug_callback(
    ScriptEngine_t* engine,
    void (*debug_callback)(const char* message, const char* stack_trace));

// 获取调用栈
char* script_context_get_call_stack(ScriptContext_t* context);

// 设置内存使用限制
int script_engine_set_memory_limit(ScriptEngine_t* engine, uint64_t max_bytes);

// 获取内存使用情况
typedef struct ScriptMemoryInfo {
    uint64_t used_bytes;
    uint64_t total_allocated_bytes;
    uint32_t loaded_scripts;
    uint32_t registered_functions;
    double memory_usage_percent;
} ScriptMemoryInfo_t;

ScriptMemoryInfo_t script_engine_get_memory_info(ScriptEngine_t* engine);
```

### 3.7 引擎配置

```c
typedef struct ScriptEngineConfig {
    char script_root[512];      // 脚本根目录
    uint32_t max_scripts;          // 最大脚本数量
    uint32_t max_execution_time_ms;  // 最大执行时间（毫秒）
    uint64_t max_memory_bytes;       // 最大内存限制
    bool enable_jit;             // 是否启用JIT编译
    bool enable_sandbox;         // 是否启用沙箱
    bool allow_file_access;       // 是否允许文件访问
    bool allow_network_access;   // 是否允许网络访问
} ScriptEngineConfig_t;

// 设置引擎配置
int script_engine_set_config(ScriptEngine_t* engine,
                               const ScriptEngineConfig_t* config);

// 获取引擎配置
ScriptEngineConfig_t script_engine_get_config(
    const ScriptEngine_t* engine);

// 重置为默认配置
int script_engine_reset_config(Script_t* engine);
```

## 4. 架构设计

### 4.1 ScriptEngine模块架构

```
┌─────────────────────────────────────────────────┐
│              ScriptEngine Module                 │
├─────────────────────────────────────────────────┤
│  Engine Management                                │
│  - script_engine_create()                       │
│  - init/shutdown                             │
├─────────────────────────────────────────────────┤
│  Script Loading                                  │
│  - load_script()                                │
│  - load_string()                               │
├─────────────────────────────────────────────────┤
│  Function Registration                           │
│  - register_function()                         │
│  - unregister_function()                       │
├─────────────────────────────────────────────────�
│  Script Execution                               │
│  - execute() (sync)                             │
│  - execute_async()                             │
├─────────────────────────────────────────────────┤
│  Context Management                            │
│  - create/destroy context                       │
│  - set/get user data                            │
├─────────────────────────────────────────────────┤
│  Debug Support                                 │
│  - enable/disable debug                           │
│  - get call stack                              │
└─────────────────────────────────────────────────┘
            ↓
    ┌───────────┴──────────┐
    │           Script Bindings         │
    │                              │
    └───────────┬──────────┘
    │                │             │
    │  LuaBinding     PythonBinding  JsBinding
    │                │             │
    │  ScriptEngine  ScriptEngine  ScriptEngine
    │                │             │
    └────────┴───────────────┘
```

### 4.2 脚本执行流程

```
Application
       │
       │ execute(function_name, args)
       │
       ├─────────────────────────────┤
       │  Create Context                 │
       │  ──────────────────────> │
       │                                │
       │  Load/Verify Script             │
       │  ──────────────────────> │
       │                                │
       │  Set Context                    │
        │  ──────────────────────> │
       │                                │
       │  Push Arguments                 │
       │  ──────────────────────> │
       │                                │
       │  Execute Script Function       │
       │  ──────────────────────> │
       │                                │
       │  Capture Result                  │
       │  ──────────────────────> │
       │                                │
       │  Destroy Context                │
       │  ──────────────────────> │
       │                                │
       │  Return Result                  │
       │  <──────────────────────│
       │                                │
       │  ──────────────────────> │
```

### 4.3 异步执行流程

```
Application Thread           Worker Thread
       │                           │
       │ execute_async()             │
       │ ───────────────────────> │
       │ return async_id             │
       │                           │
       │ do other work              │
       │                           │
       │                           │
       │ wait_async(async_id)         │
       │ ───────────────────────> │
       │                           │
       │                           │
       │                           │
       │ ─────────────────────────────────>│
       │                           │
       │ callback(result, user_data) │
       │ <──────────────────────│
       │                           │
       │                           │
       │  continue                  │
       │                           │
```

## 5. 实现细节

### 5.1 引擎创建

```c
ScriptEngine_t* script_engine_create(ScriptLanguage_t language) {
    ScriptEngine_t* engine = malloc(sizeof(ScriptEngine_t));
    if (!engine) return NULL;
    
    memset(engine, 0, sizeof(ScriptEngine_t));
    engine->language = language;
    
    // 创建互斥锁
    engine->mutex = mutex_create();
    
    // 创建回调哈希表
    engine->callbacks = hash_map_create();
    
    // 设置脚本根目录
    strcpy(engine->script_root, "./scripts/");
    
    engine->initialized = false;
    
    // 根据语言创建具体引擎
    switch (language) {
        case SCRIPT_LANG_LUA:
            engine->name = strdup("Lua");
            // TODO: 创建Lua引擎
            break;
            
        case SCRIPT_LANG_PYTHON:
            engine->name = strdup("Python");
            // TODO: 创建Python引擎
            break;
            
        case SCRIPT_LANG_JAVASCRIPT:
            engine->name = strdup("JavaScript");
            // TODO: 创建JavaScript引擎
            break;
    }
    
    return engine;
}
```

### 5.2 脚本加载

```c
int script_engine_load_script(ScriptEngine_t* engine, const char* path) {
    mutex_lock(engine->mutex);
    
    // 验证文件路径
    if (!file_exists(path)) {
        mutex_unlock(engine->mutex);
        LOG_ERROR("Script file not found: %s", path);
        return -1;
    }
    
    // 加载脚本内容
    char* script_content = read_file_content(path);
    if (!script_content) {
        mutex_unlock(engine->mutex);
        return -1;
    }
    
    // 调用引擎特定的加载函数
    int ret = engine->load_script_impl(engine, path, script_content);
    
    free(script_content);
    
    if (ret == 0) {
        engine->scripts_loaded++;
        LOG_INFO("Loaded script: %s", path);
    }
    
    mutex_unlock(engine->mutex);
    
    return ret;
}
```

### 5.3 函数执行

```c
ScriptResult_t* script_engine_execute(
    ScriptEngine_t* engine,
    const char* function_name,
    const ScriptValue_t** args,
    uint32_t arg_count) {
    
    // 创建执行上下文
    ScriptContext_t* context = script_context_create(engine);
    if (!context) {
        LOG_ERROR("Failed to create script context");
        return NULL;
    }
    
    // 获取函数信息
    ScriptFunction_t* func = hash_map_get(engine->callbacks, function_name);
    if (!func) {
        LOG_ERROR("Script function not found: %s", function_name);
        script_context_destroy(context);
        return NULL;
    }
    
    // 创建结果对象
    ScriptResult_t* result = malloc(sizeof(ScriptResult_t));
    result->success = false;
    result->value.type = SCRIPT_VALUE_NULL;
    result->error_message = NULL;
    result->execution_time_us = 0;
    
    uint64_t start_time = platform_get_current_time_us();
    
    // 执行脚本函数
    int ret = engine->execute_impl(context, func, args, arg_count, result);
    
    uint64_t elapsed_time = platform_get_current_time_us() - start_time;
    result->execution_time_us = elapsed_time;
    
    // 销毁上下文
    script_context_destroy(context);
    
    if (ret != 0) {
        LOG_ERROR("Script execution failed: %s", result->error_message);
    }
    
    engine->scripts_executed++;
    engine->execution_time_us += elapsed_time;
    
    return result;
}
```

### 5.4 异步执行

```c
typedef struct AsyncScriptTask {
    uint64_t async_id;          // 异步任务ID
    ScriptEngine_t* engine;  // 脚本引擎
    char* function_name;        // 函数名
    ScriptValue_t** args;     // 参数
    uint32_t arg_count;        // 参数数量
    void (*callback)(const ScriptResult_t* result, void* user_data);
    void* user_data;          // 用户数据
    volatile bool completed;    // 是否完成
} AsyncScriptTask_t;

static uint64_t g_next_async_id = 1;

void script_engine_execute_async(
    ScriptEngine_t* engine,
    const char* function_name,
    const ScriptValue_t** args,
    uint32_t arg_count,
    void (*callback)(const ScriptResult_t* result, void* user_data),
    void* user_data) {
    
    // 创建异步任务
    AsyncScriptTask_t* task = malloc(sizeof(AsyncScriptTask_t));
    task->async_id = atomic_fetch_and_add(&g_next_async_id, 1);
    task->engine = engine;
    task->function_name = strdup(function_name);
    
    // 复制参数
    task->arg_count = arg_count;
    if (arg_count > 0) {
        task->args = malloc(sizeof(ScriptValue_t*) * arg_count);
        memcpy(task->args, args, sizeof(ScriptValue_t*) * arg_count);
    }
    
    task->callback = callback;
    task->user_data = user_data;
    task->completed = false;
    
    // 提交到异步任务队列
    async_task_submit(engine, async_task_wrapper, task);
}

static void async_task_wrapper(void* arg) {
    AsyncScriptTask_t* task = (AsyncScriptTask_t*)arg;
    
    // 执行脚本函数
    ScriptResult_t* result = script_engine_execute(
        task->engine,
        task->function_name,
        task->args,
        task->arg_count);
    
    // 调用回调
    if (task->callback) {
        task->callback(result, task->user_data);
    }
    
    // 标记完成
    task->completed = true;
    
    // 释放任务
    free(task->function_name);
    if (task->arg_count > 0) {
        free(task->args);
    }
    free(task);
}
```

### 5.5 调试支持

```c
void script_engine_enable_debug(ScriptEngine_t* engine) {
    engine->debug_enabled = true;
    LOG_INFO("Script engine debug mode enabled");
}

char* script_context_get_call_stack(ScriptContext_t* context) {
    char* stack_trace = malloc(4096);
    if (!stack_trace) return NULL;
    
    // 获取调用栈
    context->call_depth = 0;
    // TODO: 实现调用栈跟踪
    
    return stack_trace;
}
```

## 6. 使用示例

### 6.1 基础使用

```c
#include "script_engine.h"

// C函数示例
void on_print(ScriptContext_t* context, ScriptValue_t** args, ScriptValue_t* result) {
    const char* message = script_value_as_string(args[0]);
    printf("Script called: %s\n", message);
    
    result->type = SCRIPT_VALUE_BOOL;
    result->value.boolean_value = true;
}

int main(void) {
    // 创建Lua引擎
    ScriptEngine_t* lua_engine = script_engine_create(SCRIPT_LANG_LUA);
    
    // 初始化
    script_engine_init(lua_engine);
    
    // 注册C函数
    script_engine_register_function(lua_engine,
        "print", on_print, "string", "bool");
    
    // 加载脚本
    script_engine_load_script(lua_engine, "scripts/hello.lua");
    
    // 执行脚本函数
    ScriptValue_t* args[1];
    args[0] = script_value_create_string("Hello from C!");
    
    ScriptResult_t* result = script_engine_execute(lua_engine, "print", args, 1);
    
    if (result) {
        if (result->success) {
            printf("Script executed in %lu us\n", result->execution_time_us);
        } else {
            printf("Script error: %s\n", result->error_message);
        }
        
        free(result);
    }
    
    // 清理
    script_engine_shutdown(lua_engine);
    script_engine_destroy(lua_engine);
    
    return 0;
}
```

### 6.2 异步执行

```c
void on_async_result(const ScriptResult_t* result, void* user_data) {
    if (result->success) {
        printf("Async script completed in %lu us\n", result->execution_time_us);
        if (result->value.type == SCRIPT_VALUE_NUMBER) {
            printf("Result: %f\n", result->value.number_value);
        }
    } else {
        printf("Async script failed: %s\n", result->error_message);
    }
    
    free(result);
}

int main(void) {
    ScriptEngine_t* engine = script_engine_create(SCRIPT_LANG_LUA);
    script_engine_init(engine);
    
    script_engine_register_function(engine, "process_data", process_data, "table", "table");
    
    script_engine_load_script(engine, "scripts/processor.lua");
    
    // 异步执行
    ScriptValue_t* args[1];
    args[0] = script_value_create_table(data);
    
    uint64_t async_id = script_engine_execute_async(
        engine,
        "process_data",
        args, 1,
        on_async_result,
        NULL);
    
    // 继续做其他工作
    // ...
    
    // 等待异步完成
    ScriptResult_t* result = script_engine_wait_async(engine, async_id);
    
    printf("Async execution completed\n");
    
    free(result);
    
    script_engine_shutdown(engine);
    script_engine_destroy(engine);
    return 0;
}
```

### 6.3 上下文管理

```c
void process_data(ScriptContext_t* context, ScriptValue_t** args, ScriptValue_t* result) {
    // 设置用户数据
    script_context_set_user_data(context, "user_id", "12345");
    
    // 获取用户数据
    const char* user_id = script_context_get_user_data(context, "user_id");
    printf("Processing for user: %s\n", user_id);
    
    // 处理数据
    ScriptValue_t* table = args[0];
    // ... 处理逻辑 ...
    
    // 设置结果
    result->type = SCRIPT_VALUE_TABLE;
    result->value.table_value = hash_map_create();
    // ... 设置返回值 ...
}
```

### 6.4 多引擎支持

```c
int main(void) {
    // 创建多个引擎
    ScriptEngine_t* lua_engine = script_engine_create(SCRIPT_LANG_LUA);
    ScriptEngine_t* python_engine = script_engine_create(SCRIPT_LANG_PYTHON);
    ScriptEngine_t* js_engine = script_engine_create(SCRIPT_LANG_JAVASCRIPT);
    
    // 初始化所有引擎
    script_engine_init(lua_engine);
    script_engine_init(python_engine);
    script_engine_init(js_engine);
    
    // 加载不同语言的脚本
    script_engine_load_script(lua_engine, "scripts/lua/login.lua");
    script_engine_load_script(python_engine, "scripts/python/login.py");
    script_engine_load_script(js_engine, "scripts/js/login.js");
    
    // 在不同引擎中执行相同业务逻辑
    const char* username = "test_user";
    
    // Lua
    ScriptValue_t lua_args[1];
    lua_args[0] = script_value_create_string(username);
    ScriptResult_t* lua_result = script_engine_execute(lua_engine, "login", lua_args, 1);
    
    // Python
    ScriptValue_t py_args[1];
    py_args[0] = script_value_create_string(username);
    ScriptResult_t* py_result = script_engine_execute(python_engine, "login", py_args, 1);
    
    // JavaScript
    ScriptValue_t js_args[1];
    js_args[0] = script_value_create_string(username);
    ScriptResult_t* js_result = script_engine_execute(js_engine, "login", js_args, 1);
    
    // 比较结果
    printf("Lua result: %s\n",
           lua_result->success ? "success" : "failed");
    printf("Python result: %s\n",
           py_result->success ? "success" : "failed");
    printf("JavaScript result: %s\n",
           js_result->success ? "success" : "failed");
    
    // 清理
    free(lua_result);
    free(py_result);
    free(js_result);
    
    script_engine_shutdown(lua_engine);
    script_engine_shutdown(python_engine);
    script_engine_shutdown(js_engine);
    
    script_engine_destroy(lua_engine);
    script_engine_destroy(python_engine);
    script_engine_destroy(js_engine);
    
    return 0;
}
```

### 6.5 性能监控

```c
void monitor_script_engines(void) {
    ScriptEngine_t* engines[3] = {
        lua_engine,
        python_engine,
        js_engine
    };
    
    while (1) {
        sleep(300);  // 每5分钟
        
        printf("Script Engine Statistics:\n");
        
        for (int i = 0; i < 3; ++i) {
            ScriptEngine_t* engine = engines[i];
            ScriptMemoryInfo_t mem_info = script_engine_get_memory_info(engine);
            
            printf("\n%s:\n", engine->name);
            printf("  Memory: %zu MB (%.1f%%)\n",
                   mem_info.used_bytes / (1024 * 1024),
                   mem_info.memory_usage_percent);
            printf("  Loaded Scripts: %u\n", mem_info.loaded_scripts);
            printf("  Registered Functions: %u\n", mem_info.registered_functions);
            printf("  Total Executions: %lu\n", engine->scripts_executed);
            
            if (engine->scripts_executed > 0) {
                double avg_time = (double)engine->execution_time_us /
                                   engine->scripts_executed;
                printf("  Avg Execution Time: %.2f us\n", avg_time);
            }
        }
    }
}
```

## 7. 性能优化

### 7.1 JIT编译

- LuaJIT: 启用LuaJIT编译
- Python: 启用PyPy的JIT
- JavaScript: 使用V8的JIT
- 预编译: 启动脚本预编译

### 7.2 内存优化

- 对象池: 复用脚本对象
- 垃圾回收: 定期GC
- 内存限制: 设置内存上限

### 7.3 执行优化

- 批量执行: 批量执行脚本函数
- 预加载: 预加载脚本
- 缓存结果: 缓存编译后的脚本

### 7.4 并发优化

- 独立引擎实例: 每个引擎独立线程
- 线程安全: 脚本引擎线程安全
- 异步执行: 非阻塞脚本执行

## 8. 错误处理

### 8.1 错误类型

```c
typedef enum ScriptError {
    SCRIPT_ERROR_SUCCESS = 0,
    SCRIPT_ERROR_NOT_INITIALIZED = -1,
    SCRIPT_ENGINE_ERROR_NOT_FOUND = -2,
    SCRIPT_ERROR_LOAD_FAILED = -3,
    SCRIPT_ERROR_EXECUTE_FAILED = -4,
    SCRIPT_ERROR_TIMEOUT = -5,
    SCRIPT_ERROR_OUT_OF_MEMORY = -6,
    SCRIPT_ERROR_TYPE_MISMATCH = -7,
    SCRIPT_ERROR_UNKNOWN_FUNCTION = -8
} ScriptError_t;
```

### 8.2 错误处理策略

- 加载失败: 记录错误，拒绝执行
- 执行失败: 捕获异常，记录错误堆栈
- 超时处理: 强制中断脚本执行
- 内存不足: 优雅降级

## 9. 测试策略

### 9.1 单元测试

```c
void test_script_engine_basic(void) {
    ScriptEngine_t* engine = script_engine_create(SCRIPT_LANG_LUA);
    
    int ret = script_engine_init(engine);
    assert(ret == 0);
    
    // 注册函数
    ret = script_engine_register_function(engine, "test_func", test_func, "string", "bool");
    assert(ret == 0);
    
    // 加载脚本
    ret = script_engine_load_script(engine, "tests/test_script.lua");
    assert(ret == 0);
    
    // 执行函数
    ScriptValue_t* args[1];
    args[0] = script_value_create_string("test");
    
    ScriptResult_t* result = script_engine_execute(engine, "test_func", args, 1);
    assert(result != NULL);
    assert(result->success);
    assert(result->value.boolean_value == true);
    
    free(result);
    
    script_engine_shutdown(engine);
    script_engine_destroy(engine);
}
```

### 9.2 性能测试

```c
void test_script_engine_performance(void) {
    ScriptEngine_t* engine = script_engine_create(SCRIPT_LANG_LUA);
    script_engine_init(engine);
    
    script_engine_register_function(engine, "heavy_computation",
                                     heavy_computation, "number", "number");
    
    // 加载性能测试脚本
    script_engine_load_script(engine, "tests/perf_test.lua");
    
    uint64_t start = platform_get_current_time_us();
    
    // 执行1000次脚本
    for (int i = 0; i < 1000; ++i) {
        ScriptValue_t* args[1];
        args[0] = script_value_create_number((double)i);
        
        ScriptResult_t* result = script_engine_execute(engine, "heavy_computation", args, 1);
        
        free(result);
    }
    
    uint64_t elapsed = platform_get_current_time_us() - start;
    printf("Executed 1000 script calls in %lu us (%.2f calls/sec)\n",
           elapsed, 1000000.0 / (elapsed / 1000000.0));
    
    script_engine_shutdown(engine);
    script_engine_destroy(engine);
}
```

### 9.3 压力测试

```c
void test_script_engine_stress(void) {
    ScriptEngine_t* engine = script_engine_create(SCRIPT_LANG_LUA);
    script_engine_init(engine);
    
    script_engine_register_function(engine, "stress_test", stress_test, "number", "number");
    
    script_engine_load_script(engine, "tests/stress_test.lua");
    
    const int THREAD_COUNT = 10;
    const int CALLS_PER_THREAD = 100;
    
    uint64_t start = platform_get_current_time_us();
    
    // 多线程并发执行脚本
    for (int i = 0; i < THREAD_COUNT; ++i) {
        thread_create(script_worker, engine);
    }
    
    // 等待所有线程完成
    // ...
    
    uint64_t elapsed = platform_get_current_time_us() - start;
    printf("Executed %d calls across %d threads in %lu us (%.2f calls/sec)\n",
           THREAD_COUNT * CALLS_PER_THREAD,
           THREAD_COUNT,
           elapsed,
           (THREAD_COUNT * CALLS_PER_THREAD) / (elapsed / 1000000.0));
    
    script_engine_shutdown(engine);
    script_engine_destroy(engine);
}
```

## 10. 未来扩展

### 10.1 计划功能

- 脚本热更新：运行时更新脚本文件
- 脚本依赖管理：自动管理脚本依赖
- 脚本沙箱：严格的脚本执行环境
- 脚本权限系统：细粒度权限控制
- 脚本调试器：集成IDE调试

### 10.2 性能优化

- JIT编译优化：启用所有引擎的JIT
- 脚本编译缓存：预编译并缓存
- 内存管理优化：更智能的GC策略
- 协议绑定：自动生成协议绑定

### 10.3 安全增强

- 脚本签名：验证脚本完整性
- 执行超时：可配置的执行超时
- 资源限制：CPU/内存/文件访问限制
- 异常隔离：脚本异常不影响引擎稳定性
