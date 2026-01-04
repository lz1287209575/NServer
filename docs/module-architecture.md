# NServer 模块架构设计

## 1. 整体架构

```
┌─────────────────────────────────────────────────────────────────┐
│                    Business Layer (业务层)                        │
│  ScriptEngine | ScriptBinding (Lua/Py/JS) | GameLogic          │
│  PlayerController | NPCController | EventHandlers             │
└─────────────────────────────────────────────────────────────────┘
                              ↑ 调用
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│              Core Business Layer (核心业务层)                     │
│  SessionManager | PlayerManager | GameManager                 │
│  MessageDispatcher | RoomManager | BroadcastManager          │
└─────────────────────────────────────────────────────────────────┘
                              ↑ 使用
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│                   Engine Layer (引擎层)                           │
│  AsyncNetwork | ConnectionManager | EventLoop                │
│  ProtocolCodec | ProtocolTestInterface | Timer                 │
│  ByteBuffer | Socket | IOEvent                                  │
└─────────────────────────────────────────────────────────────────┘
                              ↑ 依赖
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│              Standard Library Layer (标准库层)                    │
│  Logger | BufferPool | ThreadPool | HashMap                   │
│  ArrayList | String | Platform | Mutex/Semaphore              │
│  DynamicArray | PriorityQueue | LinkedList                     │
└─────────────────────────────────────────────────────────────────┘
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│               OS / Platform (操作系统层)                         │
│  Windows | Linux | macOS (通过Platform层抽象)                  │
└─────────────────────────────────────────────────────────────────┘
```

### 模块统计

| 层级 | 模块数量 | 说明 |
|------|----------|------|
| Standard Library Layer | 30+ | 基础设施数据结构、并发、OOP、反射、协程 |
| Engine Layer | 18+ | 异步网络、协议、定时器系统 |
| Core Business Layer | 10 | 会话/玩家/游戏/消息/广播 |
| Business Layer | 9 | 脚本引擎/绑定/逻辑/控制器 |
| **总计** | **66+** | 完全自研，零/最小第三方依赖 |
| Engine Layer | 9 | 异步网络、协议、定时器 |
| Core Business Layer | 10 | 会话/玩家/游戏/消息/广播 |
| Business Layer | 9 | 脚本引擎/绑定/逻辑/控制器 |
| **总计** | **58+** | 完全自研，零/最小第三方依赖 |

### 核心特性

- **四层架构**：严格的单向依赖，模块化设计
- **完全自研**：核心模块全部自主开发，无外部依赖
- **现代C++特性在C中的实现**：
  - 面向对象（NObject系统）
  - 反射（Reflection系统）
  - 异步编程（AsyncTask, Promise/Future）
  - 协程（Coroutine, Channel）
- **高性能**：内存池、对象池、线程池、协程调度器
- **跨平台**：通过Platform层抽象
- **C20标准**：使用最新C语言特性

## 2. 四层架构详细设计

### 2.1 Standard Library Layer (标准库层)

**职责**：提供跨平台的基础抽象和数据结构，不依赖任何第三方库

#### 2.1.1 基础设施模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **Platform** | `src/stdlib/src/platform.c` | 跨平台抽象（时间、内存、线程） | 标准库C20 |
| **Logger** | `src/stdlib/src/logger.c` | 日志系统（滚动文件、多级别） | Platform, Buffer |
| **Mutex** | `src/stdlib/src/mutex.c` | 互斥锁封装 | Platform |
| **Semaphore** | `src/stdlib/src/semaphore.c` | 信号量封装 | Platform |
| **Condition** | `src/stdlib/src/condition.c` | 条件变量封装 | Platform |
| **Thread** | `src/stdlib/src/thread.c` | 线程封装 | Platform |
| **Atomic** | `src/stdlib/src/atomic.c` | 原子操作封装 | Platform |

#### 2.1.2 内存管理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **BufferPool** | `src/stdlib/src/buffer_pool.c` | 固定大小缓冲池（复用内存） | Mutex, Atomic |
| **ObjectPool** | `src/stdlib/src/object_pool.c` | 通用对象池 | Mutex, Atomic |
| **ByteBuffer** | `src/stdlib/src/byte_buffer.c` | 字节缓冲区（读写指针） | BufferPool |
| **MemoryAllocator** | `src/stdlib/src/memory_allocator.c` | 自定义内存分配器 | Platform |

#### 2.1.3 数据结构模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **HashMap** | `src/stdlib/src/hash_map.c` | 哈希表（开放寻址法） | MemoryAllocator |
| **ArrayList** | `src/stdlib/src/array_list.c` | 动态数组 | MemoryAllocator |
| **LinkedList** | `src/stdlib/src/linked_list.c` | 双向链表 | MemoryAllocator |
| **PriorityQueue** | `src/stdlib/src/priority_queue.c` | 优先队列（堆实现） | ArrayList |
| **String** | `src/stdlib/src/string.c` | 字符串操作 | ArrayList |
| **BitSet** | `src/stdlib/src/bitset.c` | 位集合 | MemoryAllocator |

#### 2.1.4 并发模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **ThreadPool** | `src/stdlib/src/thread_pool.c` | 线程池（任务队列） | Thread, Mutex, Condition, PriorityQueue |
| **LockFreeQueue** | `src/stdlib/src/lock_free_queue.c` | 无锁队列（CAS实现） | Atomic |
| **WorkStealingPool** | `src/stdlib/src/work_stealing_pool.c` | 工作窃取线程池 | ThreadPool, LockFreeQueue |

#### 2.1.5 字符串模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **String** | `src/stdlib/src/string.c` | 字符串（动态、线程安全） | ArrayList, Atomic |
| **StringView** | `src/stdlib/src/string_view.c` | 字符串视图（零拷贝） | String |
| **StringBuilder** | `src/stdlib/src/string_builder.c` | 字符串构建器（高效拼接） | String, ArrayList |

#### 2.1.6 高级内存管理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **MemoryPool** | `src/stdlib/src/memory_pool.c` | 多级内存池（Arena/MemPool） | Mutex, MemoryAllocator |
| **BufferPool** | `src/stdlib/src/buffer_pool.c` | 固定大小缓冲池（复用内存） | Mutex, Atomic |
| **ObjectPool** | `src/stdlib/src/object_pool.c` | 通用对象池 | Mutex, Atomic |
| **ByteBuffer** | `src/stdlib/src/byte_buffer.c` | 字节缓冲区（读写指针） | BufferPool |
| **MemoryAllocator** | `src/stdlib/src/memory_allocator.c` | 自定义内存分配器 | Platform |
| **ArenaAllocator** | `src/stdlib/src/arena_allocator.c` | Arena分配器（批量分配/释放） | MemoryPool |

#### 2.1.7 面向对象模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **NObject** | `src/stdlib/src/nobject.c` | 面向对象系统（类/继承/多态） | String, HashMap, MemoryPool |
| **NClass** | `src/stdlib/src/nclass.c` | 类定义和元信息 | NObject, Reflection |
| **NInterface** | `src/stdlib/src/ninterface.c` | 接口定义 | NClass |
| **VirtualTable** | `src/stdlib/src/virtual_table.c` | 虚函数表（多态支持） | NObject |

#### 2.1.8 反射模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **Reflection** | `src/stdlib/src/reflection.c` | 反射系统（类型/字段/方法） | HashMap, String, NObject |
| **TypeInfo** | `src/stdlib/src/type_info.c` | 类型信息存储 | Reflection |
| **FieldInfo** | `src/stdlib/src/field_info.c` | 字段信息（动态访问） | Reflection, TypeInfo |
| **MethodInfo** | `src/stdlib/src/method_info.c` | 方法信息（动态调用） | Reflection, TypeInfo |

#### 2.1.9 异步任务模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **AsyncTask** | `src/stdlib/src/async_task.c` | 异步任务（Promise/Future） | ThreadPool, Coroutine |
| **Promise** | `src/stdlib/src/promise.c` | Promise对象（异步结果） | AsyncTask, Mutex, Condition |
| **Future** | `src/stdlib/src/future.c` | Future对象（等待结果） | Promise, Coroutine |
| **TaskScheduler** | `src/stdlib/src/task_scheduler.c` | 任务调度器（优先级/超时） | AsyncTask, PriorityQueue |

#### 2.1.10 协程模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **Coroutine** | `src/stdlib/src/coroutine.c` | 协程（对称/非对称） | MemoryPool, Platform |
| **CoroutineContext** | `src/stdlib/src/coroutine_context.c` | 协程上下文（保存/恢复） | Coroutine, Platform |
| **CoroutineScheduler** | `src/stdlib/src/coroutine_scheduler.c` | 协程调度器（协作式多任务） | Coroutine, Thread |
| **Channel** | `src/stdlib/src/channel.c` | 协程通道（通信） | Coroutine, LockFreeQueue |
| **WaitGroup** | `src/stdlib/src/wait_group.c` | 协程等待组 | Coroutine, Atomic |

### 2.2 Engine Layer (引擎层)

**职责**：提供ASIO风格的异步网络和协议编解码，自研核心引擎

#### 2.2.1 网络核心模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **EventLoop** | `src/engine/src/event_loop.c` | 事件循环（epoll/kqueue/IOCP） | Socket, Timer, Mutex |
| **AsyncNetwork** | `src/engine/src/async_network.c` | 异步网络（ASIO风格） | EventLoop, ConnectionManager |
| **ConnectionManager** | `src/engine/src/connection_manager.c` | 连接管理（生命周期） | HashMap, ByteBuffer |
| **Socket** | `src/engine/src/socket.c` | Socket封装（TCP/UDP） | Platform |

#### 2.2.2 I/O模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **IOEvent** | `src/engine/src/io_event.c` | I/O事件抽象 | EventLoop |
| **IOUring** | `src/engine/src/io_uring.c` | Linux io_uring支持（可选） | EventLoop |
| **WinSock** | `src/engine/src/winsock.c` | Windows Socket封装 | EventLoop |

#### 2.2.3 协议模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **ProtocolCodec** | `src/engine/src/protocol_codec.c` | 协议编解码器框架 | ByteBuffer, HashMap |
| **ProtocolTestInterface** | `src/engine/src/protocol_test_interface.c` | 协议测试接口（无客户端） | ProtocolCodec |
| **MessageFactory** | `src/engine/src/message_factory.c` | 消息工厂 | ProtocolCodec |

#### 2.2.4 定时器模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **Timer** | `src/engine/src/timer.c` | 高精度定时器 | EventLoop |
| **TimerHeap** | `src/engine/src/timer_heap.c` | 定时器堆（时间轮算法） | PriorityQueue |
| **TimerWheel** | `src/engine/src/timer_wheel.c` | 时间轮定时器（分层时间轮） | MemoryPool |
| **MinHeap** | `src/engine/src/min_heap.c` | 最小堆（定时器实现） | ArrayList |
| **TimerManager** | `src/engine/src/timer_manager.c` | 定时器管理器（统一调度） | TimerHeap, TimerWheel, EventLoop |
| **RecurringTimer** | `src/engine/src/recurring_timer.c` | 循环定时器（重复执行） | TimerManager |
| **DeadlineTimer** | `src/engine/src/deadline_timer.c` | 截止时间定时器（单次） | TimerManager |
| **TimerQueue** | `src/engine/src/timer_queue.c` | 定时器队列（FIFO） | LockFreeQueue, TimerManager |
| **Stopwatch** | `src/engine/src/stopwatch.c` | 秒表（性能计时） | Platform |
| **DelayQueue** | `src/engine/src/delay_queue.c` | 延迟队列（任务延迟执行） | TimerManager, PriorityQueue |

### 2.3 Core Business Layer (核心业务层)

**职责**：游戏服务器核心业务逻辑

#### 2.3.1 会话管理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **SessionManager** | `src/core/src/session_manager.c` | 会话管理（创建/查询/关闭） | HashMap, AsyncNetwork |
| **Session** | `src/core/src/session.c` | 会话对象 | BufferPool |

#### 2.3.2 玩家管理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **PlayerManager** | `src/core/src/player_manager.c` | 玩家管理（登录/登出） | HashMap, SessionManager |
| **Player** | `src/core/src/player.c` | 玩家对象 | String |

#### 2.3.3 游戏管理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **GameManager** | `src/core/src/game_manager.c` | 游戏管理（房间/匹配） | HashMap, PlayerManager |
| **RoomManager** | `src/core/src/room_manager.c` | 房间管理 | HashMap, PlayerManager |
| **Room** | `src/core/src/room.c` | 房间对象 | ArrayList |

#### 2.3.4 消息处理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **MessageDispatcher** | `src/core/src/message_dispatcher.c` | 消息分发（路由） | HashMap, AsyncNetwork |
| **MessageHandler** | `src/core/src/message_handler.c` | 消息处理器 | ProtocolCodec |

#### 2.3.5 广播模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **BroadcastManager** | `src/core/src/broadcast_manager.c` | 广播管理（房间/全服） | AsyncNetwork, RoomManager |

### 2.4 Business Layer (业务层)

**职责**：脚本语言绑定和游戏逻辑实现

#### 2.4.1 脚本引擎模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **ScriptEngine** | `src/business/src/script_engine.c` | 脚本引擎抽象 | HashMap |
| **ScriptBinding** | `src/business/src/script_binding.c` | 脚本绑定基础 | ScriptEngine |

#### 2.4.2 脚本绑定模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **LuaBinding** | `src/business/src/scripts/lua_binding.c` | Lua脚本绑定 | ScriptBinding, Lua库（可选） |
| **PythonBinding** | `src/business/src/scripts/python_binding.c` | Python脚本绑定 | ScriptBinding, Python库（可选） |
| **JsBinding** | `src/business/src/scripts/js_binding.c` | JavaScript脚本绑定 | ScriptBinding, QuickJS（可选） |

#### 2.4.3 游戏逻辑模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **GameLogic** | `src/business/src/game_logic.c` | 游戏逻辑框架 | ScriptEngine |
| **PlayerController** | `src/business/src/player_controller.c` | 玩家控制器 | GameLogic, Player |
| **NPCController** | `src/business/src/npc_controller.c` | NPC控制器 | GameLogic |

#### 2.4.4 事件处理模块

| 模块名 | 路径 | 核心功能 | 依赖 |
|--------|------|----------|------|
| **EventHandlers** | `src/business/src/event_handlers.c` | 事件处理器 | ScriptEngine |
| **CallbackManager** | `src/business/src/callback_manager.c` | 回调管理 | HashMap, ScriptEngine |

## 3. 模块依赖关系图

### 3.1 层间依赖

```
Business Layer
    ↓ (调用)
Core Business Layer
    ↓ (使用)
Engine Layer
    ↓ (依赖)
Standard Library Layer
    ↓ (抽象)
Platform Layer
```

### 3.2 同层模块依赖

**Standard Library Layer**：
- ThreadPool → Thread, Mutex, Condition, PriorityQueue
- BufferPool → Mutex, Atomic
- MemoryPool → MemoryAllocator, ArenaAllocator
- 所有数据结构 → MemoryAllocator
- String, StringView, StringBuilder → ArrayList, Atomic
- NObject, NClass, NInterface, VirtualTable → String, HashMap, MemoryPool, Reflection
- Reflection → HashMap, String, TypeInfo, FieldInfo, MethodInfo
- AsyncTask, Promise, Future, TaskScheduler → ThreadPool, Coroutine
- Coroutine, CoroutineContext, CoroutineScheduler, Channel, WaitGroup → MemoryPool, Platform

**Engine Layer**：
- AsyncNetwork → EventLoop, ConnectionManager
- ConnectionManager → HashMap, ByteBuffer
- Timer, TimerHeap, MinHeap → PriorityQueue
- TimerWheel → MemoryPool
- TimerManager → TimerHeap, TimerWheel, EventLoop
- RecurringTimer, DeadlineTimer → TimerManager
- TimerQueue → LockFreeQueue, TimerManager
- Stopwatch → Platform
- DelayQueue → TimerManager, PriorityQueue

**Core Business Layer**：
- SessionManager → HashMap, AsyncNetwork
- PlayerManager → HashMap, SessionManager
- MessageDispatcher → HashMap, AsyncNetwork

**Business Layer**：
- 所有脚本绑定 → ScriptBinding
- 所有控制器 → GameLogic → ScriptEngine

## 4. 自研策略（零依赖/最小依赖）

### 4.1 完全自研模块

| 类别 | 模块 | 理由 |
|------|------|------|
| 基础设施 | Platform, Logger, Mutex, Semaphore, Thread, Atomic | 跨平台抽象，必须自研 |
| 内存管理 | MemoryPool, ArenaAllocator, BufferPool, ObjectPool, MemoryAllocator, ByteBuffer | 性能优化，自定义策略 |
| 数据结构 | HashMap, ArrayList, LinkedList, PriorityQueue, MinHeap, String, BitSet | 无需依赖，C20标准库提供基础 |
| 字符串系统 | String, StringView, StringBuilder | 零拷贝、高性能字符串操作 |
| 面向对象 | NObject, NClass, NInterface, VirtualTable | C语言实现OOP，支持继承和多态 |
| 反射系统 | Reflection, TypeInfo, FieldInfo, MethodInfo | 运行时类型信息，动态调用 |
| 异步任务 | AsyncTask, Promise, Future, TaskScheduler | 异步编程，Promise/Future模式 |
| 协程系统 | Coroutine, CoroutineContext, CoroutineScheduler, Channel, WaitGroup | 协程支持，高效并发 |
| 定时器系统 | Timer, TimerHeap, TimerWheel, TimerManager, RecurringTimer, DeadlineTimer, TimerQueue, Stopwatch, DelayQueue | 高精度、多类型定时器系统 |
| 并发 | ThreadPool, LockFreeQueue, WorkStealingPool | 性能控制，自定义调度策略 |
| 网络核心 | EventLoop, AsyncNetwork, ConnectionManager, Socket | 符合宪法III：自研异步网络层 |
| 协议 | ProtocolCodec, ProtocolTestInterface | 符合宪法IV：协议测试接口 |
| 核心业务 | 所有Core Business层模块 | 业务逻辑必须自研 |
| 脚本抽象 | ScriptEngine, ScriptBinding | 符合宪法V：通用脚本抽象 |

### 4.2 可选第三方依赖（按需）

| 类别 | 库名 | 用途 | 是否必需 | 优先级 |
|------|------|------|----------|--------|
| 脚本引擎 | Lua | Lua脚本支持 | 否（可选） | 低 |
| 脚本引擎 | Python C API | Python脚本支持 | 否（可选） | 低 |
| 脚本引擎 | QuickJS | JavaScript支持 | 否（可选） | 低 |
| JSON | cJSON | JSON解析 | 否（可自研） | 中 |
| 加密 | OpenSSL | 加密/哈希 | 否（可用系统API） | 低 |
| 压缩 | zlib/zstd | 数据压缩 | 否（可选） | 低 |
| 性能分析 | perf | 性能分析 | 否（开发工具） | 低 |

### 4.3 替代方案

**JSON解析**：
- 自研简单的JSON解析器（针对协议需求）
- 或使用系统API（如Windows的JsonParse）

**加密/哈希**：
- 使用平台原生API（Windows CNG, Linux OpenSSL, macOS CommonCrypto）

**压缩**：
- 可选功能，暂不实现
- 或使用系统API（Windows Compression API, Linux zlib）

**性能分析**：
- 使用平台原生工具（Windows ETW, Linux perf, macOS Instruments）

## 5. 模块接口设计原则

### 5.1 接口稳定性

- 所有公共接口必须使用 `snake_case` 命名
- 函数返回值统一使用错误码模式
- 关键函数使用 `[[nodiscard]]` 标记
- 避免破坏性变更，版本化管理

### 5.2 错误处理

```c
typedef enum ErrorCode {
    ERROR_SUCCESS = 0,
    ERROR_INVALID_PARAM = -1,
    ERROR_OUT_OF_MEMORY = -2,
    ERROR_TIMEOUT = -3,
    ERROR_NETWORK_FAILED = -4,
    // ...
} ErrorCode_t;
```

### 5.3 资源管理

- 使用 `create_xxx()` / `destroy_xxx()` 成对函数
- 所有资源通过对象池管理
- 使用引用计数（复杂对象）

### 5.4 回调机制

```c
typedef void (*ConnectionCallback)(uint64_t conn_id, EventType event);
typedef void (*MessageCallback)(uint64_t conn_id, const Message_t* msg);
```

## 6. 模块开发顺序建议

### 阶段1：基础设施（Week 1-2）
1. Platform（跨平台抽象）
2. Logger（日志系统）
3. Mutex/Semaphore/Thread（同步原语）

### 阶段2：数据结构与内存（Week 2-3）
1. MemoryAllocator（内存分配器）
2. MemoryPool（多级内存池）
3. ArenaAllocator（Arena分配器）
4. BufferPool（缓冲池）
5. HashMap（哈希表）
6. ArrayList（动态数组）
7. ByteBuffer（字节缓冲）

### 阶段2.5：字符串系统（Week 3）
1. String（字符串）
2. StringView（字符串视图）
3. StringBuilder（字符串构建器）

### 阶段3：高级系统（Week 3-4）
1. Coroutine（协程基础）
2. CoroutineContext（协程上下文）
3. CoroutineScheduler（协程调度器）
4. Channel（协程通道）
5. WaitGroup（协程等待组）
6. NObject（面向对象系统）
7. NClass（类定义）
8. VirtualTable（虚函数表）
9. Reflection（反射系统）
10. TypeInfo（类型信息）
11. AsyncTask（异步任务）
12. Promise/Future（异步结果）
13. TaskScheduler（任务调度器）

### 阶段3.5：定时器系统（Week 4）
1. Timer（基础定时器）
2. MinHeap（最小堆）
3. TimerHeap（定时器堆）
4. TimerWheel（时间轮定时器）
5. TimerManager（定时器管理器）
6. RecurringTimer（循环定时器）
7. DeadlineTimer（截止时间定时器）
8. TimerQueue（定时器队列）
9. Stopwatch（秒表）
10. DelayQueue（延迟队列）

### 阶段4：并发支持（Week 4-5）
1. Mutex/Semaphore/Condition（同步原语）
2. Atomic（原子操作）
3. Thread（线程）
4. ThreadPool（线程池）
5. LockFreeQueue（无锁队列）
6. WorkStealingPool（工作窃取线程池）

### 阶段5：网络核心（Week 5-6）
1. Socket（Socket封装）
2. IOEvent（I/O事件）
3. EventLoop（事件循环）
4. AsyncNetwork（异步网络）
5. ConnectionManager（连接管理）

### 阶段6：协议系统（Week 7-8）
1. ProtocolCodec（协议编解码）
2. ProtocolTestInterface（协议测试接口）
3. MessageFactory（消息工厂）

### 阶段7：核心业务（Week 8-10）
1. SessionManager（会话管理）
2. PlayerManager（玩家管理）
3. MessageDispatcher（消息分发）
4. GameManager（游戏管理）
5. RoomManager（房间管理）
6. BroadcastManager（广播管理）

### 阶段8：脚本支持（Week 10-12）
1. ScriptEngine（脚本引擎抽象）
2. ScriptBinding（脚本绑定基础）
3. LuaBinding（Lua脚本绑定，可选）
4. PythonBinding（Python脚本绑定，可选）
5. JsBinding（JavaScript脚本绑定，可选）
6. GameLogic（游戏逻辑框架）
7. PlayerController（玩家控制器）
8. NPCController（NPC控制器）
9. EventHandlers（事件处理器）

### 阶段9：测试与优化（Week 12-15）
1. 单元测试（所有模块）
2. 集成测试（关键模块组合）
3. 协议测试工具
4. 性能测试与优化
5. 跨平台验证
6. 内存泄漏检测
7. 压力测试

## 7. 模块测试策略

### 7.1 单元测试

每个模块必须有对应的单元测试：
- 路径：`tests/unit/test_<module_name>.c`
- 测试框架：自研轻量级测试框架（或使用最简的assert）

### 7.2 集成测试

关键模块组合的集成测试：
- 路径：`tests/integration/test_<scenario>.c`
- 场景：会话生命周期、消息收发、房间管理等

### 7.3 协议测试

协议测试工具（符合宪法IV）：
- 路径：`tests/protocol/test_<protocol>.c`
- 功能：编码/解码测试、边界测试、性能测试

## 8. 构建系统

### 8.1 CMake结构

```cmake
# 根目录 CMakeLists.txt
cmake_minimum_required(VERSION 3.15)
project(NServer C)

set(C_STANDARD 20)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 四层架构
add_subdirectory(src/stdlib)
add_subdirectory(src/engine)
add_subdirectory(src/core)
add_subdirectory(src/business)

# 客户端示例
add_subdirectory(client_example)

# 测试
enable_testing()
add_subdirectory(tests)
```

### 8.2 构建目标

| 目标 | 说明 |
|------|------|
| `nserver_stdlib` | 标准库层 |
| `nserver_engine` | 引擎层 |
| `nserver_core` | 核心业务层 |
| `nserver_business` | 业务层 |
| `nserver` | 服务器可执行文件 |
| `client_example` | 客户端示例 |
| `test_all` | 所有测试 |

## 9. 文档体系

### 9.1 设计文档

| 文档 | 路径 | 说明 |
|------|------|------|
| 架构设计 | `docs/architecture.md` | 整体架构 |
| 模块设计 | `docs/modules.md` | 本文档 |
| 接口规范 | `docs/api/` | 各模块API文档 |
| 协议定义 | `docs/protocols/` | 网络协议定义 |

### 9.2 代码文档

| 文档 | 路径 | 说明 |
|------|------|------|
| 模块头文件 | `src/*/include/*.h` | Doxygen格式注释 |
| 示例代码 | `docs/examples/` | 使用示例 |
| 快速开始 | `docs/quickstart.md` | 快速入门 |

## 10. 里程碑

| 里程碑 | 目标 | 时间 |
|--------|------|------|
| M1: 基础设施 | Platform, Logger | Week 2 |
| M2: 数据结构 & 内存 | HashMap, ArrayList, BufferPool, MemoryPool, ArenaAllocator, MinHeap | Week 3 |
| M3: 字符串系统 | String, StringView, StringBuilder | Week 3 |
| M4: 协程系统 | Coroutine, CoroutineContext, Scheduler, Channel, WaitGroup | Week 4 |
| M5: 面向对象系统 | NObject, NClass, VirtualTable | Week 4 |
| M6: 反射系统 | Reflection, TypeInfo, FieldInfo, MethodInfo | Week 4 |
| M7: 异步任务系统 | AsyncTask, Promise, Future, TaskScheduler | Week 4 |
| M8: 定时器系统 | Timer, TimerHeap, TimerWheel, TimerManager, RecurringTimer, DeadlineTimer, TimerQueue, Stopwatch, DelayQueue | Week 5 |
| M9: 并发支持 | Mutex, Atomic, Thread, ThreadPool, LockFreeQueue, WorkStealingPool | Week 5 |
| M10: 网络核心 | EventLoop, AsyncNetwork, ConnectionManager | Week 6-7 |
| M11: 协议系统 | ProtocolCodec, ProtocolTestInterface | Week 8 |
| M12: 核心业务 | Session/Player/Message/Game/Room/Broadcast | Week 10 |
| M13: 脚本支持 | ScriptEngine, ScriptBinding, Lua/Python/JsBinding | Week 12 |
| M14: 游戏逻辑 | GameLogic, Controllers, EventHandlers | Week 13 |
| M15: 客户端示例 | 可运行的服务器+客户端 | Week 14 |
| M16: 测试完成 | 所有测试通过，跨平台验证 | Week 15 |

## 附录

### A. 模块接口命名规范

- 创建：`create_<module>()`
- 销毁：`destroy_<module>()`
- 初始化：`<module>_init()`
- 清理：`<module>_cleanup()`
- 获取：`get_<property>()`
- 设置：`set_<property>()`
- 添加：`add_<item>()`
- 移除：`remove_<item>()`
- 更新：`update_<item>()`

### B. 模块状态管理

```c
typedef enum ModuleState {
    MODULE_STATE_UNINITIALIZED,
    MODULE_STATE_INITIALIZED,
    MODULE_STATE_STARTED,
    MODULE_STATE_STOPPED,
    MODULE_STATE_ERROR
} ModuleState_t;
```

### C. 模块生命周期

```c
int <module>_init(void);          // 初始化
int <module>_start(void);         // 启动
int <module>_stop(void);          // 停止
int <module>_cleanup(void);       // 清理
```

### D. 新增模块关键概念

#### String & StringView

**String**：
- 动态字符串，自动管理内存
- 线程安全的字符串操作
- 支持字符串拼接、比较、查找

**StringView**：
- 零拷贝的字符串视图
- 不拥有内存，仅引用
- 适合子串操作和参数传递

**StringBuilder**：
- 高效的字符串构建器
- 避免频繁内存分配
- 预分配缓冲区

#### NObject 面向对象系统

**核心特性**：
- 基于C语言实现的OOP
- 支持类定义、继承、多态
- 虚函数表实现动态绑定

**类定义示例**：
```c
NClass_t* class_animal = nclass_create("Animal", NULL);
nclass_add_method(class_animal, "speak", animal_speak);

NClass_t* class_dog = nclass_create("Dog", class_animal);
nclass_add_method(class_dog, "speak", dog_speak);
```

**对象创建**：
```c
NObject_t* dog = nclass_new_instance(class_dog);
nobject_call_method(dog, "speak", NULL);
```

#### Reflection 反射系统

**核心功能**：
- 运行时类型信息（RTTI）
- 字段动态访问
- 方法动态调用
- 序列化/反序列化支持

**使用示例**：
```c
TypeInfo_t* type = reflection_get_type("Player");
FieldInfo_t* field = type_get_field(type, "name");
MethodInfo_t* method = type_get_method(type, "login");

// 动态设置字段
field_set_value(field, player, "Alice");

// 动态调用方法
method_invoke(method, player, args);
```

#### AsyncTask 异步任务

**Promise/Future模式**：
- Promise：异步任务的生产者
- Future：异步任务的消费者
- 支持链式调用

**使用示例**：
```c
Promise_t* promise = create_promise();
submit_task(promise->task, work_function);

// 等待结果
Future_t* future = promise_get_future(promise);
Result_t result = future_await(future);

// 链式调用
future_then(future, on_success, on_error);
```

#### Coroutine 协程

**协程类型**：
- 对称协程：显式yield/resume
- 非对称协程：调用者-被调用者模式

**核心组件**：
- Coroutine：协程实例
- CoroutineContext：协程上下文（寄存器、栈）
- CoroutineScheduler：协程调度器
- Channel：协程通道（通信）
- WaitGroup：协程等待组（同步）

**使用示例**：
```c
void worker_coroutine(Coroutine_t* co, void* arg) {
    for (int i = 0; i < 100; ++i) {
        do_work();
        coroutine_yield(co);  // 让出CPU
    }
}

// 启动协程
Coroutine_t* co = coroutine_create(worker_coroutine, NULL);
coroutine_schedule(co);
```

#### Channel 协程通道

**功能**：
- 协程间通信
- 支持发送/接收操作
- 阻塞/非阻塞模式

**使用示例**：
```c
Channel_t* ch = channel_create(10);

// 发送协程
coroutine_send(ch, message);

// 接收协程
Message_t* msg = coroutine_receive(ch);
```

### E. 定时器系统

**定时器类型**：

1. **Timer（基础定时器）**：
   - 单次执行定时器
   - 支持微秒级精度
   - 与EventLoop集成

2. **TimerHeap（定时器堆）**：
   - 基于最小堆实现
   - O(log n) 插入和删除
   - 适合少量定时器场景

3. **TimerWheel（时间轮定时器）**：
   - 分层时间轮算法
   - O(1) 插入和删除
   - 适合大量短时间定时器
   - 类似Linux内核的定时器实现

4. **TimerManager（定时器管理器）**：
   - 统一管理所有定时器
   - 自动选择最优算法
   - 支持动态扩容

5. **RecurringTimer（循环定时器）**：
   - 周期性执行任务
   - 可配置间隔
   - 支持暂停/恢复

6. **DeadlineTimer（截止时间定时器）**：
   - 单次执行定时器
   - 指定截止时间
   - 超时回调

7. **TimerQueue（定时器队列）**：
   - FIFO队列
   - 延迟执行任务
   - 无锁实现

8. **Stopwatch（秒表）**：
   - 高精度计时
   - 性能分析工具
   - 跨平台支持

9. **DelayQueue（延迟队列）**：
   - 延迟队列（任务延迟执行）
   - 基于时间轮实现
   - 支持优先级

**使用示例**：

```c
// 创建基础定时器
Timer_t* timer = timer_create(1000, on_timeout, NULL);
timer_start(timer);

// 创建循环定时器
RecurringTimer_t* rtimer = recurring_timer_create(5000, on_recurring, NULL);
recurring_timer_start(rtimer);

// 创建截止时间定时器
DeadlineTimer_t* dtimer = deadline_timer_create(timestamp, on_deadline, NULL);
deadline_timer_start(dtimer);

// 使用秒表计时
Stopwatch_t* sw = stopwatch_create();
stopwatch_start(sw);
// ... 执行代码 ...
uint64_t elapsed = stopwatch_elapsed_us(sw);

// 使用延迟队列
DelayQueue_t* dq = delay_queue_create();
delay_queue_push(dq, task, delay_ms);
Task_t* task = delay_queue_pop(dq);
```

**性能优化**：

- 时间轮算法：大量定时器场景O(1)复杂度
- 最小堆算法：少量定时器场景O(log n)复杂度
- 动态选择：TimerManager根据定时器数量自动选择
- 缓存友好：内存池管理定时器对象

### F. 性能优化策略

**内存池策略**：
- ArenaAllocator：批量分配，整体释放
- MemoryPool：分级管理（小/中/大对象）
- BufferPool：固定大小缓冲复用

**并发策略**：
- 线程池：任务级并发
- 协程：轻量级并发（单线程）
- 工作窃取：负载均衡

**零拷贝**：
- StringView：字符串视图
- ByteBuffer：零拷贝读写
- Channel：引用传递
int <module>_start(void);         // 启动
int <module>_stop(void);          // 停止
int <module>_cleanup(void);       // 清理
```
