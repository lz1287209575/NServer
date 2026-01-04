#ifndef SCRIPT_ENGINE_H
#define SCRIPT_ENGINE_H

#include "common.h"
#include "error_codes.h"
#include "hash_map.h"
#include "array_list.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ScriptLanguage {
    SCRIPT_LANG_LUA,
    SCRIPT_LANG_PYTHON,
    SCRIPT_LANG_JAVASCRIPT
} ScriptLanguage_t;

typedef struct ScriptEngine ScriptEngine_t;
typedef struct ScriptFunction ScriptFunction_t;
typedef struct ScriptContext ScriptContext_t;
typedef struct ScriptValue ScriptValue_t;
typedef struct ScriptResult ScriptResult_t;
typedef struct ScriptEngineConfig ScriptEngineConfig_t;
typedef struct ScriptContextStats ScriptContextStats_t;
typedef struct ScriptMemoryInfo ScriptMemoryInfo_t;

typedef enum ScriptValueType {
    SCRIPT_VALUE_NULL,
    SCRIPT_VALUE_BOOL,
    SCRIPT_VALUE_NUMBER,
    SCRIPT_VALUE_STRING,
    SCRIPT_VALUE_TABLE,
    SCRIPT_VALUE_ARRAY
} ScriptValueType_t;

typedef void (*ScriptFunc_t)(ScriptContext_t*, ScriptValue_t**, ScriptValue_t*);

struct ScriptValue {
    ScriptValueType_t type;
    union {
        bool boolean_value;
        double number_value;
        char* string_value;
        HashMap_t* table_value;
        ArrayList_t* array_value;
    } value;
};

struct ScriptFunction {
    uint64_t func_id;
    char* name;
    char* module_name;
    ScriptLanguage_t language;
    ScriptFunc_t native_function;
    const char* param_types;
    const char* return_type;
    void* user_data;
};

struct ScriptEngine {
    ScriptLanguage_t language;
    char* name;
    void* engine_context;
    void* engine_config;
    char script_root[512];
    HashMap_t* callbacks;
    uint64_t scripts_loaded;
    uint64_t scripts_executed;
    uint64_t execution_time_us;
    volatile bool initialized;
    Mutex_t* mutex;
};

struct ScriptContext {
    uint64_t context_id;
    ScriptEngine_t* engine;
    void* script_context;
    uint32_t call_depth;
    char call_stack[64][128];
    HashMap_t* user_data;
    uint64_t start_time_us;
    uint64_t execution_count;
};

struct ScriptResult {
    bool success;
    ScriptValue_t value;
    char* error_message;
    uint64_t execution_time_us;
    uint32_t call_depth;
    char call_stack[4096];
};

struct ScriptEngineConfig {
    char script_root[512];
    uint32_t max_scripts;
    uint32_t max_execution_time_ms;
    uint64_t max_memory_bytes;
    bool enable_jit;
    bool enable_sandbox;
    bool allow_file_access;
    bool allow_network_access;
};

struct ScriptContextStats {
    uint64_t context_id;
    uint32_t call_depth;
    uint64_t execution_count;
    uint64_t total_time_us;
    uint64_t avg_execution_time_us;
};

struct ScriptMemoryInfo {
    uint64_t used_bytes;
    uint64_t total_allocated_bytes;
    uint32_t loaded_scripts;
    uint32_t registered_functions;
    double memory_usage_percent;
};

// Engine management
NSERVER_API ScriptEngine_t* script_engine_create(ScriptLanguage_t language);
NSERVER_API ScriptEngine_t* script_engine_create_with_config(ScriptLanguage_t language, const ScriptEngineConfig_t* config);
NSERVER_API void script_engine_destroy(ScriptEngine_t* engine);
NSERVER_API NServerError script_engine_init(ScriptEngine_t* engine);
NSERVER_API void script_engine_shutdown(ScriptEngine_t* engine);
NSERVER_API bool script_engine_is_initialized(const ScriptEngine_t* engine);

// Script loading
NSERVER_API NServerError script_engine_load_script(ScriptEngine_t* engine, const char* path);
NSERVER_API NServerError script_engine_load_string(ScriptEngine_t* engine, const char* script);
NSERVER_API NServerError script_engine_unload_script(ScriptEngine_t* engine, const char* path);
NSERVER_API NServerError script_engine_reload_script(ScriptEngine_t* engine, const char* path);
NSERVER_API ArrayList_t* script_engine_get_loaded_scripts(ScriptEngine_t* engine);

// Function registration
NSERVER_API NServerError script_engine_register_function(ScriptEngine_t* engine, const char* function_name, ScriptFunc_t native_function, const char* param_types, const char* return_type);
NSERVER_API NServerError script_engine_unregister_function(ScriptEngine_t* engine, const char* function_name);
NSERVER_API NServerError script_engine_register_batch(ScriptEngine_t* engine, const char** function_names, ScriptFunc_t* native_functions);
NSERVER_API bool script_engine_function_exists(ScriptEngine_t* engine, const char* function_name);

// Script execution
NSERVER_API ScriptResult_t* script_engine_execute(ScriptEngine_t* engine, const char* function_name, const ScriptValue_t** args, uint32_t arg_count);
NSERVER_API void script_engine_execute_async(ScriptEngine_t* engine, const char* function_name, const ScriptValue_t** args, uint32_t arg_count, void (*callback)(const ScriptResult_t* result, void* user_data), void* user_data);
NSERVER_API bool script_engine_cancel_async(ScriptEngine_t* engine, uint64_t async_id);
NSERVER_API ScriptResult_t* script_engine_wait_async(ScriptEngine_t* engine, uint64_t async_id);

// Context management
NSERVER_API ScriptContext_t* script_context_create(ScriptEngine_t* engine);
NSERVER_API void script_context_destroy(ScriptContext_t* context);
NSERVER_API NServerError script_context_set_user_data(ScriptContext_t* context, const char* key, const void* value);
NSERVER_API void* script_context_get_user_data(ScriptContext_t* context, const char* key);
NSERVER_API ScriptContextStats_t script_context_get_stats(const ScriptContext_t* context);

// Debug support
NSERVER_API NServerError script_engine_enable_debug(ScriptEngine_t* engine);
NSERVER_API void script_engine_disable_debug(ScriptEngine_t* engine);
NSERVER_API void script_engine_set_debug_callback(ScriptEngine_t* engine, void (*debug_callback)(const char* message, const char* stack_trace));
NSERVER_API char* script_context_get_call_stack(ScriptContext_t* context);
NSERVER_API NServerError script_engine_set_memory_limit(ScriptEngine_t* engine, uint64_t max_bytes);
NSERVER_API ScriptMemoryInfo_t script_engine_get_memory_info(ScriptEngine_t* engine);

// Configuration
NSERVER_API NServerError script_engine_set_config(ScriptEngine_t* engine, const ScriptEngineConfig_t* config);
NSERVER_API ScriptEngineConfig_t script_engine_get_config(const ScriptEngine_t* engine);
NSERVER_API NServerError script_engine_reset_config(ScriptEngine_t* engine);

// Utility functions
NSERVER_API ScriptValue_t* script_value_create_null(void);
NSERVER_API ScriptValue_t* script_value_create_bool(bool value);
NSERVER_API ScriptValue_t* script_value_create_number(double value);
NSERVER_API ScriptValue_t* script_value_create_string(const char* value);
NSERVER_API ScriptValue_t* script_value_create_table(HashMap_t* value);
NSERVER_API ScriptValue_t* script_value_create_array(ArrayList_t* value);
NSERVER_API void script_value_destroy(ScriptValue_t* value);

NSERVER_API const char* script_value_as_string(const ScriptValue_t* value);
NSERVER_API double script_value_as_number(const ScriptValue_t* value);
NSERVER_API bool script_value_as_bool(const ScriptValue_t* value);

NSERVER_API void script_result_destroy(ScriptResult_t* result);

#ifdef __cplusplus
}
#endif

#endif
