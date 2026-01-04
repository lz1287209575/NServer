---
id: 0010
title: extend-timer-system-modules
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, architecture, timer-system]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: docs/module-architecture.md
    action: updated
tests: []
---

## Prompt

## User Input

```text
定时器模块也要增加
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已扩展定时器系统，新增7个定时器相关模块，完善了Engine Layer的定时器支持。

**新增定时器模块**（Engine Layer - 2.2.4节）：

1. **TimerWheel**：时间轮定时器（分层时间轮算法）- O(1)插入/删除
2. **MinHeap**：最小堆（定时器实现）- O(log n)操作
3. **TimerManager**：定时器管理器（统一调度）- 自动选择最优算法
4. **RecurringTimer**：循环定时器（重复执行）- 周期性任务
5. **DeadlineTimer**：截止时间定时器（单次）- 超时回调
6. **TimerQueue**：定时器队列（FIFO）- 延迟执行任务
7. **Stopwatch**：秒表（性能计时）- 高精度计时
8. **DelayQueue**：延迟队列（任务延迟执行）- 基于时间轮

**保留原有模块**：
- Timer：基础定时器
- TimerHeap：定时器堆

**更新内容**：

1. **Engine Layer - 2.2.4节**：扩展为9个定时器模块
2. **模块依赖关系**：添加所有新定时器模块的依赖
3. **自研模块列表**：添加"定时器系统"类别，包含所有定时器模块
4. **模块统计**：
   - Engine Layer: 17+ → 18+ 模块
   - 总模块数: 58+ → 66+ 模块
5. **开发计划调整**：
   - 阶段3.5: 定时器系统（Week 4）- 10个模块
   - 阶段4: 并发支持（Week 4-5）- 6个模块
   - 后续阶段编号和时间调整
6. **里程碑扩展**（M1-M15 → M1-M16）：
   - M8: 定时器系统（Week 5）
   - 后续里程碑时间调整（Week 15完成）
7. **附录新增章节 E**：
   - 定时器系统详解
   - 9种定时器类型说明
   - 使用示例代码
   - 性能优化策略

**定时器系统特点**：

- **多种算法**：时间轮（O(1)）、最小堆（O(log n)）、动态选择
- **多种类型**：基础定时器、循环定时器、截止时间定时器、秒表、延迟队列
- **高性能**：分层时间轮算法，适合大量短时间定时器
- **易用性**：统一的TimerManager接口，自动管理
- **跨平台**：高精度定时，支持Windows/Linux/macOS

**使用示例**：

```c
// 基础定时器
Timer_t* timer = timer_create(1000, on_timeout, NULL);
timer_start(timer);

// 循环定时器
RecurringTimer_t* rtimer = recurring_timer_create(5000, on_recurring, NULL);
recurring_timer_start(rtimer);

// 截止时间定时器
DeadlineTimer_t* dtimer = deadline_timer_create(timestamp, on_deadline, NULL);
deadline_timer_start(dtimer);

// 秒表计时
Stopwatch_t* sw = stopwatch_create();
stopwatch_start(sw);
uint64_t elapsed = stopwatch_elapsed_us(sw);

// 延迟队列
DelayQueue_t* dq = delay_queue_create();
delay_queue_push(dq, task, delay_ms);
Task_t* task = delay_queue_pop(dq);
```

**性能优化策略**：

- 时间轮算法：大量定时器场景O(1)复杂度
- 最小堆算法：少量定时器场景O(log n)复杂度
- 动态选择：TimerManager根据定时器数量自动选择
- 缓存友好：内存池管理定时器对象

## Outcome

- ✅ Impact: Extended timer system with 7 new modules (TimerWheel, MinHeap, TimerManager, RecurringTimer, DeadlineTimer, TimerQueue, Stopwatch, DelayQueue), providing comprehensive timer support with multiple algorithms (time wheel O(1), min-heap O(log n), dynamic selection)
- 🧪 Tests: N/A (architecture update)
- 📁 Files: docs/module-architecture.md updated
- 🔁 Next prompts: Ready to implement Phase 1 (Platform, Logger) followed by timer system modules in Week 4-5
- 🧠 Reflection: Timer system now provides high-performance, multi-algorithm timing solutions suitable for various use cases (high-volume short timers, periodic tasks, deadline enforcement, performance profiling, delayed execution)

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
