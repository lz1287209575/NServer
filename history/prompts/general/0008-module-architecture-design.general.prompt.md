---
id: 0008
title: module-architecture-design
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, architecture, modules]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: docs/module-architecture.md
    action: created
tests: []
---

## Prompt

## User Input

```text
初步的代码规范已经可以了,现在我们需要开始着手设计我们的模块
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已创建完整的模块架构设计文档 `docs/module-architecture.md`，包含：

**1. 整体架构**：
- 四层架构可视化图
- 层间依赖关系
- 模块间交互流程

**2. 四层架构详细设计**：

**Standard Library Layer (标准库层)**：
- 基础设施：Platform, Logger, Mutex, Semaphore, Thread, Atomic
- 内存管理：BufferPool, ObjectPool, ByteBuffer, MemoryAllocator
- 数据结构：HashMap, ArrayList, LinkedList, PriorityQueue, String, BitSet
- 并发：ThreadPool, LockFreeQueue, WorkStealingPool

**Engine Layer (引擎层)**：
- 网络核心：EventLoop, AsyncNetwork, ConnectionManager, Socket
- I/O：IOEvent, IOUring（可选）, WinSock
- 协议：ProtocolCodec, ProtocolTestInterface, MessageFactory
- 定时器：Timer, TimerHeap

**Core Business Layer (核心业务层)**：
- 会话管理：SessionManager, Session
- 玩家管理：PlayerManager, Player
- 游戏管理：GameManager, RoomManager, Room
- 消息处理：MessageDispatcher, MessageHandler
- 广播：BroadcastManager

**Business Layer (业务层)**：
- 脚本引擎：ScriptEngine, ScriptBinding
- 脚本绑定：LuaBinding, PythonBinding, JsBinding
- 游戏逻辑：GameLogic, PlayerController, NPCController
- 事件处理：EventHandlers, CallbackManager

**3. 模块依赖关系图**：
- 层间依赖（严格单向）
- 同层模块依赖关系

**4. 自研策略（零依赖/最小依赖）**：
- 完全自研：基础设施数据结构、并发、网络核心、协议、核心业务、脚本抽象
- 可选第三方：Lua/Python/QuickJS、JSON、加密、压缩
- 替代方案：使用平台原生API

**5. 模块接口设计原则**：
- 接口稳定性（snake_case、错误码、[[nodiscard]]）
- 错误处理（ErrorCode_t）
- 资源管理（create/destroy成对、对象池、引用计数）
- 回调机制（ConnectionCallback、MessageCallback）

**6. 模块开发顺序建议（8个阶段，12周）**：
- 阶段1：基础设施（Platform, Logger, 同步原语）
- 阶段2：数据结构与内存
- 阶段3：并发支持
- 阶段4：网络核心（EventLoop, AsyncNetwork）
- 阶段5：协议系统
- 阶段6：核心业务
- 阶段7：脚本支持
- 阶段8：测试与优化

**7. 模块测试策略**：
- 单元测试（每个模块）
- 集成测试（关键模块组合）
- 协议测试（符合宪法IV）

**8. 构建系统**：
- CMake结构
- 构建目标（8个）

**9. 文档体系**：
- 设计文档
- 代码文档（Doxygen格式）
- 示例代码

**10. 里程碑**：
- M1-M8共8个里程碑，12周完成

**核心特点**：
- 严格遵循四层架构
- 完全自研核心模块
- 最小化第三方依赖
- 提供协议测试接口
- 跨平台兼容
- C20标准

## Outcome

- ✅ Impact: Created comprehensive module architecture design with 30+ modules across 4 layers, fully self-developed with minimal third-party dependencies
- 🧪 Tests: N/A (architecture documentation)
- 📁 Files: docs/module-architecture.md created
- 🔁 Next prompts: Ready to begin implementing Phase 1 modules (Platform, Logger, synchronization primitives)
- 🧠 Reflection: Architecture provides clear roadmap for self-developed game server framework with minimal external dependencies, aligning with constitutional requirements for async networking, protocol testability, and script language support

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
