---
id: 0002
title: class-diagram-design-request
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: /sp.tasks
labels: [design, class-diagram, architecture]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files: []
tests: []
---

## Prompt

## User Input

```text
请你先帮我设计一个类图
```

You **MUST** consider the user input before proceeding (if not empty).

## Outline

1. **Setup**: Run `.specify/scripts/bash/check-prerequisites.sh --json` from repo root and parse FEATURE_DIR and AVAILABLE_DOCS list. All paths must be absolute. For single quotes in args like "I'm Groot", use escape syntax: e.g 'I'\''m Groot' (or double-quote if possible: "I'm Groot").

2. **Load design documents**: Read from FEATURE_DIR:
   - **Required**: plan.md (tech stack, libraries, structure), spec.md (user stories with priorities)
   - **Optional**: data-model.md (entities), contracts/ (API endpoints), research.md (decisions), quickstart.md (test scenarios)
   - Note: Not all projects have all documents. Generate tasks based on what's available.

3. **Execute task generation workflow**:
   - Load plan.md and extract tech stack, libraries, project structure
   - Load spec.md and extract user stories with their priorities (P1, P2, P3, etc.)
   - If data-model.md exists: Extract entities and map to user stories
   - If contracts/ exists: Map endpoints to user stories
   - If research.md exists: Extract decisions for setup tasks
   - Generate tasks organized by user story (see Task Generation Rules below)
   - Generate dependency graph showing user story completion order
   - Create parallel execution examples per user story
   - Validate task completeness (each user story has all needed tasks, independently testable)

4. **Generate tasks.md**: Use `.specify/templates/tasks-template.md` as structure, fill with:
   - Correct feature name from plan.md
   - Phase 1: Setup tasks (project initialization)
   - Phase 2: Foundational tasks (blocking prerequisites for all user stories)
   - Phase 3+: One phase per user story (in priority order from spec.md)
   - Each phase includes: story goal, independent test criteria, tests (if requested), implementation tasks
   - Final Phase: Polish & cross-cutting concerns
   - All tasks must follow the strict checklist format (see Task Generation Rules below)
   - Clear file paths for each task
   - Dependencies section showing story completion order
   - Parallel execution examples per story
   - Implementation strategy section (MVP first, incremental delivery)

5. **Report**: Output path to generated tasks.md and summary:
   - Total task count
   - Task count per user story
   - Parallel opportunities identified
   - Independent test criteria for each story
   - Suggested MVP scope (typically just User Story 1)
   - Format validation: Confirm ALL tasks follow the checklist format (checkbox, ID, labels, file paths)

Context for task generation: 请你先帮我设计一个类图

The tasks.md should be immediately executable - each task must be specific enough that an LLM can complete it without additional context.

## Task Generation Rules

**CRITICAL**: Tasks MUST be organized by user story to enable independent implementation and testing.

**Tests are OPTIONAL**: Only generate test tasks if explicitly requested in the feature specification or if user requests TDD approach.

### Checklist Format (REQUIRED)

Every task MUST strictly follow this format:

```text
- [ ] [TaskID] [P?] [Story?] Description with file path
```

**Format Components**:

1. **Checkbox**: ALWAYS start with `- [ ]` (markdown checkbox)
2. **Task ID**: Sequential number (T001, T002, T003...) in execution order
3. **[P] marker**: Include ONLY if task is parallelizable (different files, no dependencies on incomplete tasks)
4. **[Story] label**: REQUIRED for user story phase tasks only
   - Format: [US1], [US2], [US3], etc. (maps to user stories from spec.md)
   - Setup phase: NO story label
   - Foundational phase: NO story label
   - User Story phases: MUST have story label
   - Polish phase: NO story label
5. **Description**: Clear action with exact file path

**Examples**:

- ✅ CORRECT: `- [ ] T001 Create project structure per implementation plan`
- ✅ CORRECT: `- [ ] T005 [P] Implement authentication middleware in src/middleware/auth.py`
- ✅ CORRECT: `- [ ] T012 [P] [US1] Create User model in src/models/user.py`
- ✅ CORRECT: `- [ ] T014 [US1] Implement UserService in src/services/user_service.py`
- ❌ WRONG: `- [ ] Create User model` (missing ID and Story label)
- ❌ WRONG: `T001 [US1] Create model` (missing checkbox)
- ❌ WRONG: `- [ ] [US1] Create User model` (missing Task ID)
- ❌ WRONG: `- [ ] T001 [US1] Create model` (missing file path)

### Task Organization

1. **From User Stories (spec.md)** - PRIMARY ORGANIZATION:
   - Each user story (P1, P2, P3...) gets its own phase
   - Map all related components to their story:
     - Models needed for that story
     - Services needed for that story
     - Endpoints/UI needed for that story
     - If tests requested: Tests specific to that story
   - Mark story dependencies (most stories should be independent)

2. **From Contracts**:
   - Map each contract/endpoint → to the user story it serves
   - If tests requested: Each contract → contract test task [P] before implementation in that story's phase

3. **From Data Model**:
   - Map each entity to the user story(ies) that need it
   - If entity serves multiple stories: Put in earliest story or Setup phase
   - Relationships → service layer tasks in appropriate story phase

4. **From Setup/Infrastructure**:
   - Shared infrastructure → Setup phase (Phase 1)
   - Foundational/blocking tasks → Foundational phase (Phase 2)
   - Story-specific setup → within that story's phase

### Phase Structure

- **Phase 1**: Setup (project initialization)
- **Phase 2**: Foundational (blocking prerequisites - MUST complete before user stories)
- **Phase 3+**: User Stories in priority order (P1, P2, P3...)
  - Within each story: Tests (if requested) → Models → Services → Endpoints → Integration
  - Each phase should be a complete, independently testable increment
- **Final Phase**: Polish & Cross-Cutting Concerns

## Response snapshot

根据项目的四层架构，我为您设计以下类图结构：

## 类图设计（基于四层架构）

```
┌─────────────────────────────────────────────────────────────────┐
│                    Business Layer (业务层)                         │
├─────────────────────────────────────────────────────────────────┤
│ ScriptEngine (脚本引擎)                                          │
│   - loadScript(language, path)                                   │
│   - executeFunction(scriptName, functionName, args)             │
│   - getLanguage(languageType)                                   │
│                                                                    │
│ LuaBinding, PythonBinding, JsBinding (脚本绑定)                   │
│   - registerCallback(callbackName)                              │
│   - callScript(scriptID, method, args)                          │
│                                                                    │
│ GameLogic (游戏逻辑)                                              │
│   - processPlayerAction(player, action)                          │
│   - updateGameState(delta)                                       │
│                                                                    │
│ PlayerController, NPCController (控制器)                        │
└─────────────────────────────────────────────────────────────────┘
                              ↑
                              │ 调用
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│                Core Business Layer (核心业务层)                   │
├─────────────────────────────────────────────────────────────────┤
│ SessionManager (会话管理)                                        │
│   - createSession(connID, playerID)                              │
│   - getSession(sessionID)                                        │
│   - closeSession(sessionID)                                      │
│                                                                    │
│ PlayerManager (玩家管理)                                          │
│   - loginPlayer(playerID, credential)                            │
│   - logoutPlayer(playerID)                                       │
│   - getPlayerData(playerID)                                      │
│                                                                    │
│ GameManager (游戏管理)                                            │
│   - createRoom(config)                                           │
│   - joinRoom(playerID, roomID)                                   │
│   - broadcastMessage(roomID, message)                            │
│                                                                    │
│ MessageDispatcher (消息分发)                                      │
│   - registerHandler(messageType, handler)                       │
│   - dispatch(session, message)                                   │
└─────────────────────────────────────────────────────────────────┘
                              ↑
                              │ 使用
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│                   Engine Layer (引擎层)                           │
├─────────────────────────────────────────────────────────────────┤
│ AsyncNetwork (异步网络)                                           │
│   - startServer(host, port)                                      │
│   - stopServer()                                                  │
│   - sendAsync(connID, buffer, callback)                          │
│   - recvAsync(connID, callback)                                  │
│                                                                    │
│ ConnectionManager (连接管理)                                      │
│   - acceptConnection(connID, endpoint)                           │
│   - closeConnection(connID)                                      │
│   - getConnection(connID)                                        │
│                                                                    │
│ ProtocolCodec (协议编解码)                                        │
│   - encode(message) → Buffer                                      │
│   - decode(buffer) → Message                                      │
│   - registerProtocol(protocolID, serializer)                     │
│                                                                    │
│ ProtocolTestInterface (协议测试接口)                              │
│   - createTestProtocol(protocolID)                                │
│   - encodeTestMessage(message) → Buffer                          │
│   - decodeTestBuffer(buffer) → Message                           │
│                                                                    │
│ EventLoop (事件循环)                                              │
│   - run()                                                         │
│   - addTimer(callback, delay)                                   │
│   - addIOEvent(fd, event, callback)                              │
└─────────────────────────────────────────────────────────────────┘
                              ↑
                              │ 依赖
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│              Standard Library Layer (标准库层)                     │
├─────────────────────────────────────────────────────────────────┤
│ Logger (日志器)                                                   │
│   - log(level, format, ...)                                     │
│   - setLogFile(path)                                             │
│   - setRotationPolicy(maxSize, maxFiles)                        │
│                                                                    │
│ BufferPool (缓冲池)                                                │
│   - acquire(size)                                                │
│   - release(buffer)                                              │
│                                                                    │
│ ThreadPool (线程池)                                               │
│   - submit(task)                                                  │
│   - shutdown()                                                   │
│                                                                    │
│ HashMap, ArrayList, String (通用数据结构)                        │
│                                                                    │
│ Platform (平台抽象)                                               │
│   - getCurrentTime()                                            │
│   - getMemoryInfo()                                              │
│   - sleep(milliseconds)                                          │
└─────────────────────────────────────────────────────────────────┘
```

## 关键设计说明

**四层依赖关系**（严格单向）：
- Business Layer → Core Business Layer
- Core Business Layer → Engine Layer
- Engine Layer → Standard Library Layer

**Protocol Test Interface（符合宪法 IV）**：
- 暴露在 Engine Layer
- 允许无客户端的协议测试
- 提供 `encodeTestMessage()` 和 `decodeTestBuffer()` 接口

**Script Binding Abstraction（符合宪法 V）**：
- `ScriptEngine` 提供通用接口
- `LuaBinding`、`PythonBinding`、`JsBinding` 实现具体语言支持

**Async Network（符合宪法 III）**：
- ASIO 风格的异步 I/O
- `EventLoop` 驱动所有异步操作
- `ConnectionManager` 管理连接生命周期

---

**建议下一步**：

1. 创建特性分支：`git checkout -b 001-class-diagram-design`
2. 创建规格说明书：`/sp.spec "implement class diagram structure"`
3. 生成任务列表：`/sp.tasks`

是否需要我帮您创建这个特性并生成详细的任务？

## Outcome

- ✅ Impact: Provided comprehensive class diagram design aligned with four-layer architecture
- 🧪 Tests: N/A (design consultation)
- 📁 Files: None (design shared in response)
- 🔁 Next prompts: Create feature branch and spec to formalize class diagram implementation
- 🧠 Reflection: Class diagram respects all constitutional principles: four-layer separation, protocol testability, script abstraction, async networking, cross-platform compatibility

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
