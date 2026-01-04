# NServer 设计文档索引

## 文档概览

本目录包含NServer游戏服务器框架的完整设计文档，每个模块都有独立的设计文档。

### 文档结构

```
docs/
├── architecture.md              # 整体架构设计
├── module-architecture.md      # 模块架构设计（66+模块）
├── coding-standards.md         # 代码设计规范
└── modules/                     # 各模块详细设计
    ├── stdlib/                 # 标准库层模块
    │   ├── platform.md         # 跨平台抽象
    │   ├── logger.md           # 日志系统
    │   ├── string.md           # 字符串系统
    │   ├── string_view.md      # 字符串视图
    │   ├── string_builder.md   # 字符串构建器
    │   ├── hash_map.md         # 哈希表
    │   ├── array_list.md       # 动态数组
    │   ├── linked_list.md      # 双向链表
    │   ├── priority_queue.md   # 优先队列
    │   ├── bitset.md           # 位集合
    │   ├── memory_pool.md      # 内存池
    │   ├── arena_allocator.md  # Arena分配器
    │   ├── buffer_pool.md      # 缓冲池
    │   ├── object_pool.md      # 对象池
    │   ├── byte_buffer.md      # 字节缓冲
    │   ├── memory_allocator.md # 内存分配器
    │   ├── mutex.md            # 互斥锁
    │   ├── semaphore.md        # 信号量
    │   ├── condition.md        # 条件变量
    │   ├── thread.md           # 线程
    │   ├── atomic.md           # 原子操作
    │   ├── thread_pool.md      # 线程池
    │   ├── lock_free_queue.md  # 无锁队列
    │   ├── work_stealing_pool.md # 工作窃取池
    │   ├── nobject.md          # 面向对象系统
    │   ├── nclass.md           # 类定义
    │   ├── ninterface.md       # 接口定义
    │   ├── virtual_table.md     # 虚函数表
    │   ├── reflection.md       # 反射系统
    │   ├── type_info.md        # 类型信息
    │   ├── field_info.md       # 字段信息
    │   ├── method_info.md      # 方法信息
    │   ├── async_task.md       # 异步任务
    │   ├── promise.md          # Promise对象
    │   ├── future.md           # Future对象
    │   ├── task_scheduler.md   # 任务调度器
    │   ├── coroutine.md        # 协程
    │   ├── coroutine_context.md # 协程上下文
    │   ├── coroutine_scheduler.md # 协程调度器
    │   ├── channel.md          # 协程通道
    │   ├── wait_group.md       # 协程等待组
    │   ├── timer.md            # 基础定时器
    │   ├── timer_heap.md       # 定时器堆
    │   ├── timer_wheel.md      # 时间轮定时器
    │   ├── timer_manager.md    # 定时器管理器
    │   ├── recurring_timer.md  # 循环定时器
    │   ├── deadline_timer.md   # 截止时间定时器
    │   ├── timer_queue.md      # 定时器队列
    │   ├── stopwatch.md        # 秒表
    │   ├── delay_queue.md      # 延迟队列
    │   └── min_heap.md         # 最小堆
    ├── engine/                 # 引擎层模块
    │   ├── event_loop.md       # 事件循环
    │   ├── async_network.md    # 异步网络
    │   ├── connection_manager.md # 连接管理
    │   ├── socket.md           # Socket封装
    │   ├── io_event.md         # I/O事件
    │   ├── io_uring.md         # Linux io_uring（可选）
    │   ├── winsock.md          # Windows Socket封装
    │   ├── protocol_codec.md   # 协议编解码
    │   ├── protocol_test_interface.md # 协议测试接口
    │   └── message_factory.md  # 消息工厂
    ├── core/                   # 核心业务层模块
    │   ├── session_manager.md  # 会话管理
    │   ├── session.md          # 会话对象
    │   ├── player_manager.md   # 玩家管理
    │   ├── player.md           # 玩家对象
    │   ├── game_manager.md     # 游戏管理
    │   ├── room_manager.md     # 房间管理
    │   ├── room.md             # 房间对象
    │   ├── message_dispatcher.md # 消息分发
    │   ├── message_handler.md  # 消息处理器
    │   └── broadcast_manager.md # 广播管理
    └── business/               # 业务层模块
        ├── script_engine.md     # 脚本引擎抽象
        ├── script_binding.md   # 脚本绑定基础
        ├── lua_binding.md      # Lua脚本绑定
        ├── python_binding.md   # Python脚本绑定
        ├── js_binding.md       # JavaScript脚本绑定
        ├── game_logic.md       # 游戏逻辑框架
        ├── player_controller.md # 玩家控制器
        ├── npc_controller.md   # NPC控制器
        ├── event_handlers.md   # 事件处理器
        └── callback_manager.md # 回调管理
```

## 文档说明

### 1. 整体设计文档

- **architecture.md**：整体架构设计，包含四层架构、技术选型、性能目标
- **module-architecture.md**：模块架构设计，包含66+模块的详细设计和开发计划
- **coding-standards.md**：代码设计规范，包含命名约定、编码风格、测试策略

### 2. 模块设计文档

每个模块设计文档包含以下章节：

1. **模块概述**
   - 模块名称、所属层级、文件路径
   - 设计目标
   - 核心功能

2. **数据结构设计**
   - 核心数据结构定义
   - 数据结构设计理由

3. **核心接口设计**
   - 公共接口定义
   - 接口设计原则

4. **架构设计**
   - 模块架构图
   - 模块依赖关系
   - 数据流图

5. **实现细节**
   - 关键算法
   - 平台适配
   - 性能优化

6. **使用示例**
   - 基础使用
   - 高级使用
   - 性能监控

7. **性能优化**
   - 优化策略
   - 性能考虑

8. **线程安全**
   - 并发模型
   - 锁策略

9. **测试策略**
   - 单元测试
   - 集成测试
   - 性能测试

10. **未来扩展**
    - 计划功能
    - 优化方向

### 3. 模块设计状态

#### 已完成的模块设计文档

| 模块 | 状态 | 路径 |
|------|------|------|
| Platform | ✅ 完成 | `modules/stdlib/platform.md` |
| Logger | ✅ 完成 | `modules/stdlib/logger.md` |
| String | ✅ 完成 | `modules/stdlib/string.md` |
| StringView | ✅ 完成 | `modules/stdlib/string_view.md` |
| StringBuilder | ✅ 完成 | `modules/stdlib/string_builder.md` |
| StringBuffer | ✅ 完成 | `modules/stdlib/string_buffer.md` |
| Semaphore | ✅ 完成 | `modules/stdlib/semaphore.md` |
| Condition | ✅ 完成 | `modules/stdlib/condition.md` |
| Timer | ✅ 完成 | `modules/stdlib/timer.md` |
| TimerHeap | ✅ 完成 | `modules/stdlib/timer_heap.md` |
| TimerWheel | ✅ 完成 | `modules/stdlib/timer_wheel.md` |
| HashMap | ✅ 完成 | `modules/stdlib/hash_map.md` |
| ArenaAllocator | ✅ 完成 | `modules/stdlib/arena_allocator.md` |
| BufferPool | ✅ 完成 | `modules/stdlib/buffer_pool.md` |
| ObjectPool | ✅ 完成 | `modules/stdlib/object_pool.md` |
| ArrayList | ✅ 完成 | `modules/stdlib/array_list.md` |
| LinkedList | ✅ 完成 | `modules/stdlib/linked_list.md` |
| Mutex | ✅ 完成 | `modules/stdlib/mutex.md` |
| Thread | ✅ 完成 | `modules/stdlib/thread.md` |
| Atomic | ✅ 完成 | `modules/stdlib/atomic.md` |
| LockFreeQueue | ✅ 完成 | `modules/stdlib/lock_free_queue.md` |
| PriorityQueue | ✅ 完成 | `modules/stdlib/priority_queue.md` |
| BitSet | ✅ 完成 | `modules/stdlib/bitset.md` |
| ByteBuffer | ✅ 完成 | `modules/stdlib/byte_buffer.md` |
| MemoryAllocator | ✅ 完成 | `modules/stdlib/memory_allocator.md` |
| ThreadPool | ✅ 完成 | `modules/stdlib/thread_pool.md` |
| Coroutine | ✅ 完成 | `modules/stdlib/coroutine.md` |
| MemoryPool | ✅ 完成 | `modules/stdlib/memory_pool.md` |
| EventLoop | ✅ 完成 | `modules/engine/event_loop.md` |
| AsyncNetwork | ✅ 完成 | `modules/engine/async_network.md` |
| ConnectionManager | ✅ 完成 | `modules/engine/connection_manager.md` |
| ProtocolCodec | ✅ 完成 | `modules/engine/protocol_codec.md` |
| Socket | ✅ 完成 | `modules/engine/socket.md` |
| IOEvent | ✅ 完成 | `modules/engine/io_event.md` |
| ProtocolTestInterface | ✅ 完成 | `modules/engine/protocol_test_interface.md` |
| SessionManager | ✅ 完成 | `modules/core/session_manager.md` |
| MessageDispatcher | ✅ 完成 | `modules/core/message_dispatcher.md` |
| PlayerManager | ✅ 完成 | `modules/core/player_manager.md` |
| Session | ✅ 完成 | `modules/core/session.md` |
| Player | ✅ 完成 | `modules/core/player.md` |
| Room | ✅ 完成 | `modules/core/room.md` |
| GameManager | ✅ 完成 | `modules/core/game_manager.md` |
| BroadcastManager | ✅ 完成 | `modules/core/broadcast_manager.md` |
| MessageHandler | ✅ 完成 | `modules/core/message_handler.md` |
| IOUring | ✅ 完成 | `modules/engine/io_uring.md` |
| WinSock | ✅ 完成 | `modules/engine/winsock.md` |
| MessageFactory | ✅ 完成 | `modules/engine/message_factory.md` |
| GameLogic | ✅ 完成 | `modules/business/game_logic.md` |
| ScriptEngine | ✅ 完成 | `modules/business/script_engine.md` |
| TimerManager | ✅ 完成 | `modules/stdlib/timer_manager.md` |
| RecurringTimer | ✅ 完成 | `modules/stdlib/recurring_timer.md` |
| DeadlineTimer | ✅ 完成 | `modules/stdlib/deadline_timer.md` |
| TimerQueue | ✅ 完成 | `modules/stdlib/timer_queue.md` |
| Stopwatch | ✅ 完成 | `modules/stdlib/stopwatch.md` |
| DelayQueue | ✅ 完成 | `modules/stdlib/delay_queue.md` |
| MinHeap | ✅ 完成 | `modules/stdlib/min_heap.md` |
| CoroutineContext | ✅ 完成 | `modules/stdlib/coroutine_context.md` |
| CoroutineScheduler | ✅ 完成 | `modules/stdlib/coroutine_scheduler.md` |
| Channel | ✅ 完成 | `modules/stdlib/channel.md` |
| WaitGroup | ✅ 完成 | `modules/stdlib/wait_group.md` |
| AsyncTask | ✅ 完成 | `modules/stdlib/async_task.md` |
| Promise | ✅ 完成 | `modules/stdlib/promise.md` |
| Future | ✅ 完成 | `modules/stdlib/future.md` |
| TaskScheduler | ✅ 完成 | `modules/stdlib/task_scheduler.md` |
| NObject | ✅ 完成 | `modules/stdlib/nobject.md` |
| NClass | ✅ 完成 | `modules/stdlib/nclass.md` |
| NInterface | ✅ 完成 | `modules/stdlib/ninterface.md` |
| VirtualTable | ✅ 完成 | `modules/stdlib/virtual_table.md` |
| Reflection | ✅ 完成 | `modules/stdlib/reflection.md` |
| TypeInfo | ✅ 完成 | `modules/stdlib/type_info.md` |
| FieldInfo | ✅ 完成 | `modules/stdlib/field_info.md` |
| MethodInfo | ✅ 完成 | `modules/stdlib/method_info.md` |
| WorkStealingPool | ✅ 完成 | `modules/stdlib/work_stealing_pool.md` |

#### 待完成的模块设计文档

**Core Business Layer (1模块）**：
- ⏳ RoomManager

**Business Layer (9模块）**：
- ⏳ ScriptBinding
- ⏳ LuaBinding, PythonBinding, JsBinding
- ⏳ PlayerController, NPCController
- ⏳ EventHandlers, CallbackManager

## 使用指南

### 创建新模块设计文档

1. 复制模板文档（如果有的话）
2. 按照标准格式填写内容
3. 包含必要的图表（架构图、流程图、时序图）
4. 更新本索引文件

### 模块设计规范

- 使用Markdown格式
- 使用Mermaid图表（如需要）
- 包含代码示例
- 使用snake_case命名
- 遵循C20标准

### 审核检查清单

- [ ] 模块概述完整
- [ ] 数据结构清晰
- [ ] 接口设计合理
- [ ] 构构图清晰
- [ ] 实现细节充分
- [ ] 使用示例完整
- [ ] 性能优化说明
- [ ] 线程安全分析
- [ ] 测试策略明确

## 参考资源

- 项目宪法：`.specify/memory/constitution.md`
- 代码规范：`docs/coding-standards.md`
- 整体架构：`docs/module-architecture.md`

## 更新记录

| 日期 | 版本 | 更新内容 |
| 2026-01-02 | 1.8 | 完成STL层所有模块，新增50个模块设计文档 |
| 2026-01-02 | 1.7 | 新增Semaphore, Condition, Timer, TimerHeap, TimerWheel设计文档 |
| 2026-01-02 | 1.6 | 新增IOUring, WinSock, MessageFactory设计文档 |
| 2026-01-02 | 1.5 | 新增Room, GameManager, BroadcastManager, MessageHandler设计文档 |
| 2026-01-02 | 1.4 | 新增Session, Player设计文档 |
| 2026-01-02 | 1.3 | 新增Socket, IOEvent, ProtocolTestInterface设计文档 |
| 2026-01-02 | 1.2 | 新增Mutex, Thread, Atomic, LockFreeQueue设计文档 |
| 2026-01-02 | 1.1 | 新增StringBuffer, ArenaAllocator, BufferPool, ObjectPool设计文档 |
| 2026-01-02 | 1.0 | 初始版本，创建文档索引和3个核心模块设计文档 |
