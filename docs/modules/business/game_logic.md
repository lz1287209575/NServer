# GameLogic 模块设计文档

## 1. 模块概述

**模块名称**：GameLogic
**所属层级**：Business Layer
**文件路径**：`src/business/include/game_logic.h`, `src/business/src/game_logic.c`
**职责**：提供游戏逻辑框架，处理游戏规则和事件

### 1.1 设计目标

- 游戏框架：提供通用游戏逻辑框架
- 事件驱动：事件驱动的游戏处理
- 规则引擎：可配置的游戏规则
- 脚本集成：与脚本引擎深度集成
- 性能优化：高效的逻辑处理

### 1.2 核心功能

| 功能 | 描述 |
|------|------|
| 游戏规则 | 定义和管理游戏规则 |
| 游戏事件 | 处理游戏事件和回调 |
| 游戏状态 | 管理游戏状态机 |
| 脚本绑定 | 绑定游戏逻辑到脚本 |
| 规则验证 | 验证游戏行为是否符合规则 |
| 游戏统计 | 游戏统计数据 |

## 2. 数据结构设计

### 2.1 游戏状态

```c
typedef enum GameState {
    GAME_STATE_IDLE,           // 空闲
    GAME_STATE_WAITING,        // 等待玩家
    GAME_STATE_PLAYING,        // 游戏中
    GAME_STATE_PAUSED,         // 暂停
    GAME_STATE_FINISHED        // 结束
} GameState_t;
```

### 2.2 游戏规则

```c
typedef struct GameRule {
    char rule_id[64];          // 规则ID
    char name[128];            // 规则名称
    char description[512];     // 规则描述

    // 规则配置
    void* config;             // 规则配置（JSON）
    size_t config_size;

    // 规则验证函数
    int (*validate)(struct GameLogic* game, const void* action, void* user_data);

    // 规则执行函数
    int (*execute)(struct GameLogic* game, void* action, void* user_data);

    // 规则优先级
    uint32_t priority;

    // 启用状态
    bool enabled;

    void* user_data;
} GameRule_t;
```

### 2.3 游戏事件

```c
typedef enum GameEventType {
    GAME_EVENT_PLAYER_JOIN,      // 玩家加入
    GAME_EVENT_PLAYER_LEAVE,     // 玩家离开
    GAME_EVENT_GAME_START,       // 游戏开始
    GAME_EVENT_GAME_END,         // 游戏结束
    GAME_EVENT_ROUND_START,      // 回合开始
    GAME_EVENT_ROUND_END,        // 回合结束
    GAME_EVENT_PLAYER_ACTION,    // 玩家行动
    GAME_EVENT_PLAYER_SCORE,     // 玩家得分
    GAME_EVENT_PLAYER_DIE,       // 玩家死亡
    GAME_EVENT_CUSTOM            // 自定义事件
} GameEventType_t;

typedef struct GameEvent {
    GameEventType_t type;        // 事件类型
    uint64_t timestamp;         // 时间戳
    uint64_t player_id;         // 相关玩家ID
    uint64_t room_id;           // 相关房间ID

    // 事件数据
    void* data;                 // 事件数据
    size_t data_size;

    // 元数据
    HashMap_t* metadata;        // 元数据
} GameEvent_t;
```

### 2.4 游戏逻辑

```c
typedef struct GameLogic {
    char game_id[64];          // 游戏ID
    char game_name[128];       // 游戏名称
    uint64_t room_id;          // 关联房间ID

    // 游戏状态
    GameState_t state;         // 状态
    uint64_t current_round;     // 当前回合

    // 游戏规则
    ArrayList_t* rules;        // 规则列表

    // 游戏事件
    LockFreeQueue_t* event_queue;  // 事件队列

    // 事件处理器
    HashMap_t* event_handlers;     // 事件处理器（event_type -> handler）

    // 脚本引擎
    ScriptEngine_t* script_engine;  // 脚本引擎

    // 游戏数据
    HashMap_t* game_data;      // 游戏数据
    HashMap_t* player_data;   // 玩家数据

    // 统计信息
    uint64_t total_events;     // 总事件数
    uint64_t total_actions;    // 总行动数

    volatile bool running;
    Mutex_t mutex;
} GameLogic_t;
```

### 2.5 事件处理器

```c
typedef int (*GameEventHandler)(GameLogic_t* game, const GameEvent_t* event, void* user_data);

typedef struct GameEventHandlerInfo {
    GameEventType_t event_type;     // 事件类型
    char handler_name[64];         // 处理器名称
    GameEventHandler handler_func;  // 处理函数
    void* user_data;               // 用户数据

    // 统计信息
    uint64_t handled_count;        // 已处理事件数

    bool enabled;
} GameEventHandlerInfo_t;
```

## 3. 核心接口设计

### 3.1 创建和销毁

```c
// 创建游戏逻辑
GameLogic_t* game_logic_create(const char* game_id, const char* game_name);

// 创建游戏逻辑（指定脚本引擎）
GameLogic_t* game_logic_create_with_engine(const char* game_id,
                                            const char* game_name,
                                            ScriptEngine_t* script_engine);

// 销毁游戏逻辑
void game_logic_destroy(GameLogic_t* game);
```

### 3.2 游戏规则管理

```c
// 添加游戏规则
int game_logic_add_rule(GameLogic_t* game, GameRule_t* rule);

// 移除游戏规则
int game_logic_remove_rule(GameLogic_t* game, const char* rule_id);

// 获取游戏规则
GameRule_t* game_logic_get_rule(GameLogic_t* game, const char* rule_id);

// 获取所有规则
ArrayList_t* game_logic_get_all_rules(GameLogic_t* game);

// 启用/禁用规则
int game_logic_enable_rule(GameLogic_t* game, const char* rule_id, bool enabled);
```

### 3.3 游戏状态管理

```c
// 设置游戏状态
int game_logic_set_state(GameLogic_t* game, GameState_t state);

// 获取游戏状态
GameState_t game_logic_get_state(const GameLogic_t* game);

// 开始游戏
int game_logic_start(GameLogic_t* game);

// 暂停游戏
int game_logic_pause(GameLogic_t* game);

// 恢复游戏
int game_logic_resume(GameLogic_t* game);

// 结束游戏
int game_logic_end(GameLogic_t* game);
```

### 3.4 游戏事件

```c
// 触发游戏事件
int game_logic_trigger_event(GameLogic_t* game, const GameEvent_t* event);

// 触发游戏事件（简化版）
int game_logic_trigger_event_simple(GameLogic_t* game,
                                    GameEventType_t type,
                                    uint64_t player_id,
                                    void* data,
                                    size_t data_size);

// 玩家加入事件
int game_logic_player_join(GameLogic_t* game, uint64_t player_id);

// 玩家离开事件
int game_logic_player_leave(GameLogic_t* game, uint64_t player_id);

// 玩家行动事件
int game_logic_player_action(GameLogic_t* game,
                              uint64_t player_id,
                              const char* action_type,
                              void* action_data,
                              size_t action_size);

// 玩家得分事件
int game_logic_player_score(GameLogic_t* game, uint64_t player_id, int32_t score);
```

### 3.5 事件处理器

```c
// 注册事件处理器
int game_logic_register_event_handler(GameLogic_t* game,
                                        GameEventType_t event_type,
                                        const char* handler_name,
                                        GameEventHandler handler_func,
                                        void* user_data);

// 注销事件处理器
int game_logic_unregister_event_handler(GameLogic_t* game,
                                         GameEventType_t event_type,
                                         const char* handler_name);

// 获取事件处理器
GameEventHandlerInfo_t* game_logic_get_event_handler(
    GameLogic_t* game,
    GameEventType_t event_type,
    const char* handler_name);
```

### 3.6 游戏数据

```c
// 设置游戏数据
int game_logic_set_game_data(GameLogic_t* game,
                               const char* key,
                               void* value);

// 获取游戏数据
void* game_logic_get_game_data(GameLogic_t* game, const char* key);

// 移除游戏数据
int game_logic_remove_game_data(GameLogic_t* game, const char* key);

// 设置玩家数据
int game_logic_set_player_data(GameLogic_t* game,
                                uint64_t player_id,
                                const char* key,
                                void* value);

// 获取玩家数据
void* game_logic_get_player_data(GameLogic_t* game,
                                   uint64_t player_id,
                                   const char* key);

// 移除玩家数据
int game_logic_remove_player_data(GameLogic_t* game,
                                   uint64_t player_id,
                                   const char* key);
```

### 3.7 游戏控制

```c
// 启动游戏逻辑
int game_logic_start_loop(GameLogic_t* game);

// 停止游戏逻辑
void game_logic_stop_loop(GameLogic_t* game);

// 等待游戏逻辑停止
void game_logic_wait(GameLogic_t* game);

// 检查游戏逻辑是否运行
bool game_logic_is_running(const GameLogic_t* game);
```

### 3.8 规则验证

```c
// 验证玩家行动
int game_logic_validate_action(GameLogic_t* game,
                               uint64_t player_id,
                               const char* action_type,
                               void* action_data,
                               size_t action_size);

// 执行玩家行动
int game_logic_execute_action(GameLogic_t* game,
                              uint64_t player_id,
                              const char* action_type,
                              void* action_data,
                              size_t action_size);
```

### 3.9 脚本集成

```c
// 加载游戏脚本
int game_logic_load_script(GameLogic_t* game, const char* script_path);

// 加载游戏脚本字符串
int game_logic_load_script_string(GameLogic_t* game, const char* script);

// 调用游戏脚本函数
ScriptResult_t* game_logic_call_script(GameLogic_t* game,
                                        const char* function_name,
                                        const ScriptValue_t** args,
                                        uint32_t arg_count);
```

### 3.10 统计信息

```c
// 获取游戏统计信息
typedef struct GameLogicStats {
    char game_id[64];          // 游戏ID
    GameState_t state;         // 状态
    uint64_t current_round;   // 当前回合
    uint64_t total_events;     // 总事件数
    uint64_t total_actions;    // 总行动数
    uint32_t rule_count;       // 规则数
    uint32_t handler_count;    // 处理器数
} GameLogicStats_t;

GameLogicStats_t game_logic_get_stats(GameLogic_t* game);
```

## 4. 架构设计

### 4.1 GameLogic模块架构

```
┌─────────────────────────────────────────┐
│         GameLogic Module                │
├─────────────────────────────────────────┤
│  Game Management                        │
│  - start/pause/resume/end              │
│  - set/get state                       │
├─────────────────────────────────────────┤
│  Rule Management                        │
│  - add/remove rule                     │
│  - validate/execute action            │
├─────────────────────────────────────────┤
│  Event Management                       │
│  - trigger event                       │
│  - register/unregister handler        │
│  - player join/leave/action/score    │
├─────────────────────────────────────────┤
│  Game Data                              │
│  - set/get/remove game data           │
│  - set/get/remove player data          │
├─────────────────────────────────────────┤
│  Script Integration                     │
│  - load script                         │
│  - call script function               │
└─────────────────────────────────────────┘
            ↓
    ┌───────┴────────┐
    │                │
ScriptEngine  EventQueue  HashMap
    │                │
    └────────────────┘
```

### 4.2 游戏事件处理流程

```
Player Action
        │
        │ player_action()
        │
        ↓
   Validate Action
        │
        ├─> 遍历所有规则
        │     ├─> 规则验证
        │     └─> 全部通过?
        │
        ├─> Yes ──> 继续执行
        └─> No  ──> 拒绝行动
                    │
                    └─> 返回错误
        ↓
   Execute Action
        │
        │ 触发事件
        │
        ↓
   Game Event
        │
        │ trigger_event()
        │
        ├─────────────────────────────┐
        │                             │
        │ 事件队列                     │
        │
        ├─────────────────────────────┤
        │                             │
        │ 触发处理器                     │
        │
        ├─────────────────────────────┤
        │  事件处理器1                   │
        │  ├─> handler_func(event)    │
        │  └─> 返回结果               │
        │  事件处理器2                   │
        │  └─> ...                    │
        │
        ↓
   Update Game State
        │
        │ 更新游戏数据和状态
        │
        └─> 完成
```

### 4.3 游戏状态机

```
     ┌──────┐
     │ IDLE │
     └───┬──┘
         │ start()
         ↓
     ┌───────┐
     │WAITING│
     └───┬───┘
         │ 所有玩家准备就绪
         ↓
     ┌───────┐
     │PLAYING│◄──┐
     └───┬───┘   │
         │ pause()│ resume()
         ↓        │
     ┌───────┐   │
     │PAUSED │───┘
     └───┬───┘
         │ end() / 所有玩家离开
         ↓
     ┌─────────┐
     │FINISHED │
     └─────────┘
```

## 5. 实现细节

### 5.1 游戏逻辑创建

```c
GameLogic_t* game_logic_create(const char* game_id, const char* game_name) {
    GameLogic_t* game = malloc(sizeof(GameLogic_t));
    if (!game) return NULL;

    memset(game, 0, sizeof(GameLogic_t));

    // 初始化基本信息
    strncpy(game->game_id, game_id, sizeof(game->game_id));
    strncpy(game->game_name, game_name, sizeof(game->game_name));

    // 初始化状态
    game->state = GAME_STATE_IDLE;
    game->current_round = 0;
    game->running = false;

    // 创建规则列表
    game->rules = array_list_create();

    // 创建事件队列
    game->event_queue = lock_free_queue_create();

    // 创建事件处理器哈希表
    game->event_handlers = hash_map_create();

    // 创建游戏数据
    game->game_data = hash_map_create();
    game->player_data = hash_map_create();

    // 初始化互斥锁
    mutex_init(&game->mutex);

    return game;
}
```

### 5.2 事件触发

```c
int game_logic_trigger_event(GameLogic_t* game, const GameEvent_t* event) {
    if (!game || !event) return -1;

    game->total_events++;

    // 添加到事件队列
    lock_free_queue_push(game->event_queue, (void*)event);

    // 触发事件处理器
    mutex_lock(&game->mutex);

    // 获取事件处理器列表
    ArrayList_t* handlers = hash_map_get(game->event_handlers,
                                          format("%d", event->type));
    if (handlers) {
        for (size_t i = 0; i < array_list_size(handlers); i++) {
            GameEventHandlerInfo_t* handler = array_list_get(handlers, i);
            if (handler && handler->enabled) {
                // 执行处理器
                int ret = handler->handler_func(game, event, handler->user_data);
                handler->handled_count++;

                if (ret != 0) {
                    LOG_ERROR("Event handler failed: type=%d, handler=%s, error=%d",
                              event->type, handler->handler_name, ret);
                }
            }
        }
    }

    mutex_unlock(&game->mutex);

    return 0;
}
```

### 5.3 规则验证

```c
int game_logic_validate_action(GameLogic_t* game,
                               uint64_t player_id,
                               const char* action_type,
                               void* action_data,
                               size_t action_size) {
    mutex_lock(&game->mutex);

    // 遍历所有规则
    for (size_t i = 0; i < array_list_size(game->rules); i++) {
        GameRule_t* rule = array_list_get(game->rules, i);
        if (!rule || !rule->enabled) continue;

        // 执行规则验证
        int ret = rule->validate(game, action_data, rule->user_data);
        if (ret != 0) {
            LOG_WARN("Rule validation failed: rule=%s, action=%s, player=%lu",
                      rule->rule_id, action_type, player_id);
            mutex_unlock(&game->mutex);
            return ret;
        }
    }

    mutex_unlock(&game->mutex);

    return 0;
}
```

### 5.4 脚本集成

```c
int game_logic_load_script(GameLogic_t* game, const char* script_path) {
    if (!game->script_engine) {
        LOG_ERROR("Script engine not initialized");
        return -1;
    }

    // 加载脚本
    int ret = script_engine_load_script(game->script_engine, script_path);
    if (ret != 0) {
        LOG_ERROR("Failed to load script: %s", script_path);
        return ret;
    }

    LOG_INFO("Script loaded: %s", script_path);

    return 0;
}

ScriptResult_t* game_logic_call_script(GameLogic_t* game,
                                        const char* function_name,
                                        const ScriptValue_t** args,
                                        uint32_t arg_count) {
    if (!game->script_engine) {
        LOG_ERROR("Script engine not initialized");
        return NULL;
    }

    // 调用脚本函数
    ScriptResult_t* result = script_engine_execute(
        game->script_engine,
        function_name,
        args,
        arg_count);

    if (!result || !result->success) {
        LOG_ERROR("Script function failed: %s", function_name);
    }

    return result;
}
```

### 5.5 事件处理循环

```c
static void* event_loop_thread(void* arg) {
    GameLogic_t* game = (GameLogic_t*)arg;

    while (game->running) {
        // 从队列获取事件
        GameEvent_t* event = lock_free_queue_pop(game->event_queue);
        if (!event) {
            usleep(1000);  // 1ms
            continue;
        }

        // 处理事件
        game_logic_trigger_event(game, event);

        // 清理事件
        if (event->data) {
            free(event->data);
        }
        if (event->metadata) {
            hash_map_destroy(event->metadata);
        }
        free(event);
    }

    return NULL;
}

int game_logic_start_loop(GameLogic_t* game) {
    if (game->running) return 0;

    game->running = true;

    // 创建事件处理线程
    game->event_thread = thread_create(event_loop_thread, game);
    if (!game->event_thread) {
        game->running = false;
        return -1;
    }

    LOG_INFO("Game logic loop started: game=%s", game->game_id);

    return 0;
}
```

## 6. 使用示例

### 6.1 创建游戏逻辑

```c
#include "game_logic.h"

int main(void) {
    // 创建游戏逻辑
    GameLogic_t* game = game_logic_create("poker", "Texas Hold'em");
    if (!game) {
        LOG_ERROR("Failed to create game logic");
        return -1;
    }

    // 创建脚本引擎
    ScriptEngine_t* lua_engine = script_engine_create(SCRIPT_LANG_LUA);
    script_engine_init(lua_engine);

    // 设置脚本引擎
    game->script_engine = lua_engine;

    // 加载游戏脚本
    game_logic_load_script(game, "scripts/poker.lua");

    // 启动游戏逻辑循环
    game_logic_start_loop(game);

    // ... 运行游戏 ...

    // 清理
    game_logic_stop_loop(game);
    game_logic_wait(game);
    game_logic_destroy(game);

    return 0;
}
```

### 6.2 添加游戏规则

```c
// 最小玩家数规则验证
int validate_min_players(GameLogic_t* game, const void* action, void* user_data) {
    uint32_t* player_count = (uint32_t*)game_logic_get_game_data(game, "player_count");
    uint32_t min_players = *(uint32_t*)user_data;

    if (player_count && *player_count < min_players) {
        return -1;  // 玩家不足
    }

    return 0;
}

int main(void) {
    GameLogic_t* game = game_logic_create("poker", "Texas Hold'em");

    // 添加最小玩家数规则
    GameRule_t* min_players_rule = malloc(sizeof(GameRule_t));
    strncpy(min_players_rule->rule_id, "min_players", sizeof(min_players_rule->rule_id));
    strncpy(min_players_rule->name, "Minimum Players", sizeof(min_players_rule->name));
    min_players_rule->validate = validate_min_players;
    min_players_rule->execute = NULL;
    min_players_rule->priority = 1;
    min_players_rule->enabled = true;

    uint32_t min_players = 2;
    min_players_rule->user_data = &min_players;

    game_logic_add_rule(game, min_players_rule);

    return 0;
}
```

### 6.3 注册事件处理器

```c
// 玩家加入事件处理器
int on_player_join(GameLogic_t* game, const GameEvent_t* event, void* user_data) {
    uint64_t player_id = event->player_id;

    // 增加玩家计数
    uint32_t* player_count = game_logic_get_game_data(game, "player_count");
    if (!player_count) {
        player_count = malloc(sizeof(uint32_t));
        *player_count = 0;
        game_logic_set_game_data(game, "player_count", player_count);
    }

    (*player_count)++;

    LOG_INFO("Player joined: player_id=%lu, total=%u", player_id, *player_count);

    // 检查是否可以开始游戏
    if (*player_count >= 2 && game->state == GAME_STATE_WAITING) {
        game_logic_start(game);
    }

    return 0;
}

int main(void) {
    GameLogic_t* game = game_logic_create("poker", "Texas Hold'em");

    // 注册玩家加入事件处理器
    game_logic_register_event_handler(game,
                                       GAME_EVENT_PLAYER_JOIN,
                                       "OnPlayerJoin",
                                       on_player_join,
                                       NULL);

    return 0;
}
```

### 6.4 玩家行动

```c
void on_player_action(uint64_t conn_id, const ActionRequest_t* req, void* user_data) {
    GameLogic_t* game = (GameLogic_t*)game;
    SessionManager_t* session_mgr = (SessionManager_t*)user_data;

    // 获取会话
    Session_t* session = session_manager_get_by_conn(session_mgr, conn_id);
    if (!session) {
        LOG_ERROR("Session not found: conn_id=%lu", conn_id);
        return;
    }

    // 验证行动
    int ret = game_logic_validate_action(game,
                                         session->player_id,
                                         req->action_type,
                                         req->action_data,
                                         req->action_size);

    if (ret != 0) {
        // 行动无效
        ActionResponse_t resp;
        resp.result = ACTION_RESULT_INVALID;
        async_network_send(network, conn_id, &resp, sizeof(resp), NULL, NULL);
        return;
    }

    // 执行行动
    ret = game_logic_execute_action(game,
                                    session->player_id,
                                    req->action_type,
                                    req->action_data,
                                    req->action_size);

    if (ret == 0) {
        // 行动成功
        ActionResponse_t resp;
        resp.result = ACTION_RESULT_SUCCESS;
        async_network_send(network, conn_id, &resp, sizeof(resp), NULL, NULL);
    } else {
        // 行动失败
        ActionResponse_t resp;
        resp.result = ACTION_RESULT_FAILED;
        async_network_send(network, conn_id, &resp, sizeof(resp), NULL, NULL);
    }
}
```

### 6.5 脚本调用

```c
// 在Lua脚本中定义游戏逻辑
/*
-- poker.lua

function on_game_start(game_data)
    print("Game started!")
    -- 初始化游戏数据
    game_data["round"] = 0
    game_data["pot"] = 0
    return true
end

function on_player_action(player_id, action_type, action_data)
    print("Player action: " .. player_id .. ", " .. action_type)
    -- 处理玩家行动
    return true
end
*/

int main(void) {
    GameLogic_t* game = game_logic_create("poker", "Texas Hold'em");

    // 创建脚本引擎
    ScriptEngine_t* lua_engine = script_engine_create(SCRIPT_LANG_LUA);
    script_engine_init(lua_engine);
    game->script_engine = lua_engine;

    // 加载脚本
    game_logic_load_script(game, "scripts/poker.lua");

    // 注册C函数到脚本
    script_engine_register_function(lua_engine, "send_message", send_message);

    // 开始游戏时调用脚本
    ScriptValue_t* args[1];
    args[0] = script_value_create_table(game->game_data);

    ScriptResult_t* result = game_logic_call_script(game, "on_game_start", args, 1);

    if (result && result->success) {
        LOG_INFO("Game started successfully");
    } else {
        LOG_ERROR("Failed to start game: %s", result->error_message);
    }

    free(result);

    return 0;
}
```

## 7. 性能优化

### 7.1 优化策略

- 无锁队列：事件队列无锁实现
- 脚本缓存：预加载并缓存脚本
- 批量处理：批量处理事件
- 异步处理：异步执行耗时操作

### 7.2 性能考虑

- 事件处理延迟：<10ms
- 事件吞吐量：>10000事件/秒
- 规则验证：<1ms
- 脚本执行：<100ms（复杂操作）

## 8. 线程安全

### 8.1 并发模型

- 互斥锁：整个游戏逻辑一个锁
- 无锁队列：事件队列无锁
- 读写分离：读取游戏数据使用读锁

## 9. 测试策略

### 9.1 单元测试

```c
void test_game_logic_basic(void) {
    GameLogic_t* game = game_logic_create("test", "Test Game");

    // 设置状态
    game_logic_set_state(game, GAME_STATE_PLAYING);
    assert(game_logic_get_state(game) == GAME_STATE_PLAYING);

    // 触发事件
    game_logic_player_join(game, 1);
    game_logic_player_join(game, 2);

    // 获取统计
    GameLogicStats_t stats = game_logic_get_stats(game);
    assert(stats.total_events == 2);

    game_logic_destroy(game);
}
```

### 9.2 集成测试

```c
void test_game_logic_integration(void) {
    GameLogic_t* game = game_logic_create("poker", "Texas Hold'em");

    // 注册事件处理器
    game_logic_register_event_handler(game,
                                       GAME_EVENT_PLAYER_JOIN,
                                       "OnPlayerJoin",
                                       on_player_join,
                                       NULL);

    // 添加玩家
    game_logic_player_join(game, 1);
    game_logic_player_join(game, 2);

    // 验证状态
    GameLogicStats_t stats = game_logic_get_stats(game);
    assert(stats.total_events == 2);

    game_logic_destroy(game);
}
```

## 10. 未来扩展

### 10.1 计划功能

- AI玩家：支持AI玩家
- 观战系统：玩家观战功能
- 录像回放：游戏录像和回放
- 游戏大厅：游戏大厅系统

### 10.2 性能优化

- 协程优化：使用协程处理事件
- 规则引擎：高性能规则引擎
- 热更新：运行时更新游戏逻辑
- 跨服游戏：支持跨服游戏
