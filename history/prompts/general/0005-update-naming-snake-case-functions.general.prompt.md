---
id: 0005
title: update-naming-snake-case-functions
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, naming-convention, snake_case]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: docs/coding-standards.md
    action: updated
tests: []
---

## Prompt

## User Input

```text
所有的函数，应该和变量一样使用snake_case
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已更新 `docs/coding-standards.md`，将所有函数命名从camelCase统一为snake_case：

**更新内容**：

1. **第2.3节 函数命名规范**：
   - 公共函数：`camelCase` → `snake_case`
   - 内部函数：统一使用 `static` + `snake_case`（可选下划线前缀）
   - 示例代码全部更新

2. **文档中所有camelCase函数名已替换为snake_case**：
   - 会话管理：`createSession` → `create_session`, `getSession` → `get_session`, `closeSession` → `close_session`
   - 日志：`logInfo` → `log_info`, `logError` → `log_error`
   - 网络：`startServer` → `start_server`, `createConnection` → `create_connection`, `closeConnection` → `close_connection`
   - 异步网络：`asyncNetwork_sendAsync` → `async_network_send_async`
   - 缓冲池：`bufferPool_acquire` → `buffer_pool_acquire`, `createBufferPool` → `create_buffer_pool`
   - 协议：`createProtocolCodec` → `create_protocol_codec`, `encodeTestMessage` → `encode_test_message`, `decodeTestBuffer` → `decode_test_buffer`
   - 脚本绑定：`createLuaBinding` → `create_lua_binding`, `createPythonBinding` → `create_python_binding`, `createJsBinding` → `create_js_binding`
   - 平台抽象：`platform_getMemoryInfo` → `platform_get_memory_info`, `platform_getCurrentTime` → `platform_get_current_time`
   - 其他：`processMessage` → `process_message`, `functionWithErrorHandling` → `function_with_error_handling`

**命名规则**：
- 所有函数统一使用 `snake_case`
- 与变量命名规则保持一致
- 提高代码可读性和C语言惯例符合度
- 所有示例代码已同步更新

## Outcome

- ✅ Impact: Updated all function naming from camelCase to snake_case for consistency with variable naming
- 🧪 Tests: N/A (documentation update)
- 📁 Files: docs/coding-standards.md updated
- 🔁 Next prompts: None - coding standards now enforce consistent snake_case naming for all functions
- 🧠 Reflection: Unified snake_case naming improves readability and aligns with C language conventions, making code more consistent and maintainable

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
