# Implementation Plan: Phase 1 - Foundation Implementation

**Branch**: `phase-1-foundation` | **Date**:2026-01-02 | **Spec**: [NServer Module Architecture](../../docs/module-architecture.md)
**Input**: Module design docs from `docs/modules/`

## Summary

This implementation plan covers the **first coding phase** of the NServer project, focusing on building the foundational infrastructure. This phase implements the core Standard Library (STL) and Engine Layer modules to establish a solid base for higher-level business logic. The goal is to complete all 52 STL modules and 10 Engine modules, providing complete platform abstractions, data structures, concurrency primitives, async networking, and protocol handling.

**Primary Requirements:**
1. Implement all Standard Library modules following the 4-layer architecture
2. Complete all Engine Layer modules for async networking and event handling
3. Ensure C20 standard compliance and cross-platform compatibility
4. Provide comprehensive testing for all modules
5. Establish build infrastructure and CI/CD pipeline

**Technical Approach:**
- Bottom-up implementation: Start with platform abstractions, then data structures, then concurrency primitives
- Test-driven development: Write tests before or alongside implementation
- Modular design: Each module independently testable and usable
- Continuous integration: Automate testing for all platforms

## Technical Context

**Language/Version**: C20 (ISO/IEC 9899:2024, Standard C only, no platform-specific APIs)
**Primary Dependencies**: Self-developed async network layer (ASIO-style), self-developed standard library
**Storage**: 
- In-memory data structures (HashMap, ArrayList, LinkedList, etc.)
- Rolling log files in `logs/` directory with rotation
- No external database or storage systems in this phase
**Testing**: 
- Unit tests for each module (tests/unit/)
- Integration tests for layered interactions (tests/integration/)
- Protocol test interfaces for clientless testing (tests/protocol/)
- CMake-based test runner
**Target Platform**: Windows, Linux, macOS (cross-platform)
**Compilers**: GCC 13+, Clang 17+, MSVC 2022+ (C20 standard)
**Project Type**: C game server framework with client example
**Performance Goals**:
- Support 10,000+ concurrent connections
- < 1ms average message processing latency
- < 10ms maximum message processing latency
- Memory overhead < 100MB for 1,000 concurrent connections
**Constraints**: 
- Four-layer architecture (Standard Library → Engine → Core Business → Business)
- Strict layer separation with no circular dependencies
- Rolling log persistence with file rotation and retention limits
- Generic script language support foundation (abstract interfaces only)

**Scale/Scope**:
- 52 STL modules
- 10 Engine modules
- ~50,000 lines of C code (estimated)
- ~200+ test cases
- Support for 10+ protocol types (defined in Engine layer)

## Constitution Check

*GATE: Must pass before Phase 1 implementation begins. Re-check after completion.*

- [ ] **I. Four-Layer Architecture**: Does implementation respect strict layer separation? Are there any circular dependencies?
  - **Verification**: Each module's `include/` only imports from lower layers
  - **Tools**: Dependency graph analysis using include-what-you-use
  - **Acceptance**: No upward dependencies; clean dependency DAG

- [ ] **II. Cross-Platform Compatibility**: Is all code standard C with no platform-specific APIs? Will it compile on Windows, Linux, macOS with GCC/Clang/MSVC?
  - **Verification**: All platform-specific code isolated to `platform.h`
  - **Tools**: CI/CD pipeline tests on all 3 platforms with all 3 compilers
  - **Acceptance**: Clean compilation with `-std=c20` and `-Wall -Werror` on all platforms

- [ ] **III. Self-Developed Async Networking**: Is network layer self-developed following ASIO-style patterns? Are third-party network libraries avoided in core layer?
  - **Verification**: No external network libraries (no libevent, no Boost.Asio, no asio)
  - **Acceptance**: Custom AsyncNetwork, EventLoop, Socket implementations

- [ ] **IV. Protocol Testability**: Are all network protocols exposing programmatic test interfaces? Can protocols be tested without a running client?
  - **Verification**: ProtocolTestInterface provides mock protocol generation
  - **Acceptance**: All protocol testable via `tests/protocol/` tools

- [ ] **V. Generic Script Language Support**: Is script layer abstracted to support multiple languages? Is business logic prioritized for script implementation?
  - **Verification**: ScriptEngine provides abstract interface; business logic exposed via callbacks
  - **Acceptance**: ScriptEngine abstraction defined; Lua/Python/JS bindings in later phases

- [ ] **VI. Rolling Log Persistence**: Is logging configured with file rotation and retention limits? Are critical operations logged appropriately?
  - **Verification**: Logger module supports rotation and retention; all critical paths logged
  - **Acceptance**: Logger configured; logs/ directory with rotation policies

## Project Structure

### Documentation (this feature)

```text
docs/
├── architecture.md              # Overall architecture
├── module-architecture.md        # Complete module design
├── coding-standards.md           # Code standards
└── modules/                     # Module design docs
    ├── stdlib/                   # 52 completed module docs
    └── engine/                   # 10 completed module docs
```

### Source Code (repository root)

```text
src/
├── stdlib/                      # Standard Library Layer
│   ├── include/
│   │   ├── platform.h           # Platform abstraction
│   │   ├── logger.h             # Logging system
│   │   ├── string.h             # String utilities
│   │   ├── hash_map.h           # Hash map
│   │   ├── array_list.h         # Dynamic array
│   │   ├── linked_list.h        # Linked list
│   │   ├── priority_queue.h     # Priority queue
│   │   ├── bitset.h             # Bit set
│   │   ├── memory_allocator.h   # Memory allocator interface
│   │   ├── memory_pool.h        # Memory pool
│   │   ├── arena_allocator.h    # Arena allocator
│   │   ├── buffer_pool.h        # Buffer pool
│   │   ├── object_pool.h        # Object pool
│   │   ├── byte_buffer.h        # Byte buffer
│   │   ├── mutex.h              # Mutex
│   │   ├── semaphore.h          # Semaphore
│   │   ├── condition.h          # Condition variable
│   │   ├── thread.h             # Thread
│   │   ├── atomic.h             # Atomic operations
│   │   ├── thread_pool.h        # Thread pool
│   │   ├── lock_free_queue.h    # Lock-free queue
│   │   ├── work_stealing_pool.h # Work-stealing pool
│   │   ├── nobject.h            # Object base class
│   │   ├── nclass.h             # Class definition
│   │   ├── ninterface.h         # Interface definition
│   │   ├── virtual_table.h      # Virtual function table
│   │   ├── reflection.h         # Reflection system
│   │   ├── type_info.h          # Type information
│   │   ├── field_info.h         # Field information
│   │   ├── method_info.h        # Method information
│   │   ├── async_task.h         # Async task
│   │   ├── promise.h            # Promise
│   │   ├── future.h             # Future
│   │   ├── task_scheduler.h     # Task scheduler
│   │   ├── coroutine.h          # Coroutine
│   │   ├── coroutine_context.h  # Coroutine context
│   │   ├── coroutine_scheduler.h # Coroutine scheduler
│   │   ├── channel.h            # Coroutine channel
│   │   ├── wait_group.h         # Coroutine wait group
│   │   ├── timer.h              # Timer
│   │   ├── timer_heap.h         # Timer heap
│   │   ├── timer_wheel.h        # Timer wheel
│   │   ├── timer_manager.h      # Timer manager
│   │   ├── recurring_timer.h    # Recurring timer
│   │   ├── deadline_timer.h     # Deadline timer
│   │   ├── timer_queue.h        # Timer queue
│   │   ├── stopwatch.h          # Stopwatch
│   │   ├── delay_queue.h        # Delay queue
│   │   └── min_heap.h           # Min heap
│   └── src/
│       ├── platform.c
│       ├── logger.c
│       ├── string.c
│       └── ... (52 module implementations)
│
├── engine/                      # Engine Layer
│   ├── include/
│   │   ├── event_loop.h         # Event loop
│   │   ├── async_network.h      # Async network
│   │   ├── connection_manager.h # Connection manager
│   │   ├── socket.h             # Socket wrapper
│   │   ├── io_event.h           # I/O event
│   │   ├── io_uring.h           # Linux io_uring
│   │   ├── winsock.h            # Windows Socket
│   │   ├── protocol_codec.h     # Protocol codec
│   │   ├── protocol_test_interface.h # Protocol test interface
│   │   └── message_factory.h    # Message factory
│   ├── src/
│   │   ├── event_loop.c
│   │   ├── async_network.c
│   │   ├── connection_manager.c
│   │   ├── socket.c
│   │   ├── io_event.c
│   │   ├── io_uring.c
│   │   ├── winsock.c
│   │   ├── protocol_codec.c
│   │   ├── protocol_test_interface.c
│   │   └── message_factory.c
│   └── protocols/
│       ├── login_protocol.h      # Login protocol definition
│       ├── game_protocol.h      # Game protocol definition
│       └── ... (other protocols)
│
├── core/                        # Core Business Layer (placeholder for Phase 2)
│   ├── include/
│   └── src/
│
└── business/                    # Business Layer (placeholder for Phase 3)
    ├── include/
    └── src/
        └── scripts/             # Script language bindings (Phase 3+)

client_example/                  # Client example demonstrating protocol usage
├── src/
│   └── client.c               # Simple TCP/UDP client
└── protocols/                  # Protocol definitions matching server

tests/
├── unit/                        # Unit tests (one test file per module)
│   ├── test_platform.c
│   ├── test_logger.c
│   ├── test_string.c
│   └── ... (62+ test files)
├── integration/                 # Integration tests
│   ├── test_event_loop_integration.c
│   ├── test_async_network_integration.c
│   └── test_protocol_integration.c
└── protocol/                    # Protocol test tools (clientless)
    ├── test_login_protocol.c
    ├── test_game_protocol.c
    └── protocol_test_runner.c

scripts/                         # Script language support (Phase 3+)
├── lua/
├── python/
└── js/

build/                           # Build output
├── include/                     # Generated headers
├── lib/                        # Static/dynamic libraries
└── bin/                        # Executables

docs/                            # Documentation
├── api/                         # Generated API docs
└── examples/                    # Usage examples

logs/                            # Rolling log files
└── nserver*.log                # Auto-rotated log files

tools/                           # Development tools
└── codegen/                     # Code generation tools
```

**Structure Decision**: 
- Strict four-layer directory structure
- Include headers separated from implementation
- Protocols defined in engine/protocols/ with matching definitions in client_example/protocols/
- Test structure mirrors source structure
- Protocol test tools in tests/protocol/ for clientless testing

## Implementation Phases

### Phase 1.1: Platform & Basic Infrastructure (Week 1-2)
**Modules**: Platform, Logger, String, MemoryAllocator
**Goals**: 
- Establish platform abstraction layer
- Set up logging infrastructure
- Implement basic string utilities
- Create memory allocator base interface

**Deliverables**:
- Working platform.h with all platform abstractions
- Logger with file rotation
- String library with basic operations
- Memory allocator interface

**Acceptance Criteria**:
- All tests pass on Windows, Linux, macOS
- Logger writes to logs/ with rotation
- String operations match design specs

### Phase 1.2: Data Structures (Week 3-5)
**Modules**: HashMap, ArrayList, LinkedList, PriorityQueue, BitSet, ByteBuffer
**Goals**:
- Implement all standard data structures
- Ensure O(1) average case for hash operations
- Provide efficient array and list operations

**Deliverables**:
- Complete data structure library
- Comprehensive test coverage
- Performance benchmarks

**Acceptance Criteria**:
- All data structure operations match complexity guarantees
- Memory usage within 10% of design estimates
- No memory leaks

### Phase 1.3: Memory Management (Week 6)
**Modules**: MemoryPool, ArenaAllocator, BufferPool, ObjectPool
**Goals**:
- Implement all pool allocators
- Optimize memory allocation patterns
- Provide memory leak detection tools

**Deliverables**:
- All memory pool implementations
- Memory leak detection integration
- Performance comparisons

**Acceptance Criteria**:
- Pool allocators faster than generic allocator
- No fragmentation in long-running tests
- Leak detection functional

### Phase 1.4: Concurrency Primitives (Week 7-8)
**Modules**: Mutex, Semaphore, Condition, Thread, Atomic, ThreadPool, LockFreeQueue, WorkStealingPool
**Goals**:
- Implement all synchronization primitives
- Provide thread-safe data structures
- Optimize for high-concurrency scenarios

**Deliverables**:
- Complete concurrency library
- Thread-safe queue implementations
- Work-stealing thread pool

**Acceptance Criteria**:
- All primitives pass thread safety tests
- No deadlocks in stress tests
- Scalability benchmarks meet requirements

### Phase 1.5: Object-Oriented & Reflection (Week 9)
**Modules**: NObject, NClass, NInterface, VirtualTable, Reflection, TypeInfo, FieldInfo, MethodInfo
**Goals**:
- Implement OOP system in C
- Provide runtime type information
- Support method dispatch via vtables

**Deliverables**:
- Complete OOP system
- Reflection infrastructure
- RTTI implementation

**Acceptance Criteria**:
- Inheritance and polymorphism functional
- Reflection can query all type information
- Virtual method dispatch overhead < 50ns

### Phase 1.6: Async & Coroutines (Week 10-11)
**Modules**: AsyncTask, Promise, Future, TaskScheduler, Coroutine, CoroutineContext, CoroutineScheduler, Channel, WaitGroup
**Goals**:
- Implement async/await pattern
- Provide coroutine system
- Implement channels for communication

**Deliverables**:
- Complete async task system
- Coroutine scheduler
- Channel implementations

**Acceptance Criteria**:
- Async/await pattern functional
- Coroutine context switching < 1μs
- Channels support buffered/unbuffered modes

### Phase 1.7: Timer System (Week 12)
**Modules**: Timer, TimerHeap, TimerWheel, TimerManager, RecurringTimer, DeadlineTimer, TimerQueue, Stopwatch, DelayQueue, MinHeap
**Goals**:
- Implement complete timer system
- Support high-precision timers
- Provide efficient timer management

**Deliverables**:
- Complete timer library
- Multiple timer strategies (heap, wheel)
- Timer manager with auto-selection

**Acceptance Criteria**:
- Timer precision < 1ms
- Supports 10,000+ concurrent timers
- No timer drift over 24h test

### Phase 1.8: Event Loop & Async Network (Week 13-14)
**Modules**: EventLoop, AsyncNetwork, ConnectionManager, Socket, IOEvent
**Goals**:
- Implement event loop abstraction
- Implement async networking
- Provide connection management

**Deliverables**:
- Cross-platform event loop
- Async TCP/UDP networking
- Connection manager with limits

**Acceptance Criteria**:
- Event loop processes 100k+ events/second
- Supports 10k+ concurrent connections
- Connection limits enforced

### Phase 1.9: Platform-Specific I/O (Week 15)
**Modules**: IOUring, WinSock
**Goals**:
- Implement Linux io_uring backend
- Implement Windows WinSock backend
- Provide platform-optimized I/O

**Deliverables**:
- IOUring implementation
- WinSock implementation
- Platform detection and selection

**Acceptance Criteria**:
- io_uring outperforms epoll on Linux
- WinSock outperforms epoll on Windows
- Graceful fallback to poll

### Phase 1.10: Protocol & Messaging (Week 16)
**Modules**: ProtocolCodec, ProtocolTestInterface, MessageFactory
**Goals**:
- Implement protocol codec
- Provide protocol test interface
- Implement message factory

**Deliverables**:
- Protocol codec framework
- Protocol test tools
- Message factory with pooling

**Acceptance Criteria**:
- Protocol serialization efficient (< 100ns)
- Protocol test interface functional
- Message pool reduces allocations by 80%+

## Complexity Tracking

> **Fill ONLY if Constitution Check has violations that must be justified**

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Custom OOP system | Need OOP patterns in pure C for performance and control | C++ runtime overhead unacceptable; GObject too heavy; macros-only OOP insufficient |
| Custom async networking | Need ASIO-style patterns with platform optimizations | Boost.Asio too heavy; asio C++ only; libevent not C20 compatible |
| Custom timer system | Need hierarchical timer wheel for 10k+ timers | Single timer queue insufficient for scale; heap-based timers too slow for many concurrent timers |

## Testing Strategy

### Unit Tests
- **Scope**: Individual module functionality
- **Framework**: Custom test framework using C (or GoogleTest if C++ allowed)
- **Coverage**: >90% line coverage for all modules
- **Automation**: Run on every commit via CI/CD

### Integration Tests
- **Scope**: Layer interactions and complex scenarios
- **Examples**:
  - Event loop + async network integration
  - Timer + event loop integration
  - Thread pool + async task integration
- **Coverage**: All module interfaces exercised in integration

### Protocol Tests
- **Scope**: Protocol correctness without clients
- **Tools**: tests/protocol/ directory with mock protocol generators
- **Coverage**: All protocol types and edge cases

### Performance Tests
- **Scope**: Benchmarks for critical paths
- **Metrics**: Throughput, latency, memory usage
- **Baselines**: Documented in design docs

### Stress Tests
- **Scope**: Long-running stability tests
- **Duration**: 24+ hours
- **Scenarios**: 
  - 10k concurrent connections
  - 100k+ timers
  - High-frequency message processing

## Build & CI/CD

### Build System
- **Primary**: CMake 3.20+
- **Targets**: 
  - `nserver`: Main server executable
  - `nserver_static`: Static library
  - `nserver_shared`: Shared library
  - `client_example`: Example client
  - `tests`: All tests
  - `protocol_tests`: Protocol test tools

### Platforms & Compilers
| Platform | Compiler | Flags |
|----------|----------|-------|
| Linux (Ubuntu 22.04+) | GCC 13+ | `-std=c20 -Wall -Werror -O2` |
| Linux | Clang 17+ | `-std=c20 -Wall -Werror -O2` |
| macOS (12+) | Clang 17+ | `-std=c20 -Wall -Werror -O2` |
| Windows (10+) | MSVC 2022+ | `/std:c20 /W4 /WX /O2` |

### CI/CD Pipeline
- **Tools**: GitHub Actions
- **Stages**:
  1. Build (all platforms, all compilers)
  2. Test (unit, integration, protocol)
  3. Performance (benchmarks)
  4. Code Quality (static analysis, coverage)
- **Trigger**: Every push to `phase-1-foundation` branch
- **Status Checks**: All checks must pass before merge

## Documentation

### API Documentation
- **Tool**: Doxygen
- **Generation**: Automatic via CI/CD
- **Output**: docs/api/html/
- **Requirements**: All public APIs documented

### Usage Examples
- **Location**: docs/examples/
- **Content**: 
  - Basic platform usage
  - Data structure examples
  - Concurrency examples
  - Event loop examples
  - Network examples

### Architecture Documentation
- **Updates**: Maintain architecture.md with implementation notes
- **Decisions**: Record ADRs (Architecture Decision Records) for major decisions
- **Metrics**: Track progress against module completion

## Risk Management

### High Risks
1. **Platform-specific I/O implementation complexity**
   - **Mitigation**: Start with poll-based event loop; add io_uring/WinSock later
   - **Fallback**: Poll-based backend always available

2. **C20 compiler support across all platforms**
   - **Mitigation**: Use compiler-specific C20 features conditionally
   - **Fallback**: Implement C17 compatibility layer if needed

3. **Memory safety in complex concurrent code**
   - **Mitigation**: Extensive use of sanitizers (ASan, TSan, UBSan)
   - **Testing**: Fuzz testing for data structures

### Medium Risks
1. **Performance not meeting requirements**
   - **Mitigation**: Early performance benchmarks; optimize hot paths
   - **Fallback**: Adjust architecture based on profiling

2. **Testing coverage insufficient**
   - **Mitigation**: Mandate >90% coverage; enforce via CI/CD
   - **Fallback**: Manual code review for untestable code

## Success Criteria

### Must Have (Blocking)
- [ ] All 52 STL modules implemented and tested
- [ ] All 10 Engine modules implemented and tested
- [ ] Code compiles and tests pass on Windows, Linux, macOS
- [ ] CI/CD pipeline functional and green
- [ ] No critical memory leaks (valgrind clean)
- [ ] Constitution checks pass

### Should Have (Important)
- [ ] Performance benchmarks meet requirements
- [ ] Code coverage >90%
- [ ] API documentation complete
- [ ] Usage examples provided
- [ ] Protocol test tools functional

### Nice to Have (Bonus)
- [ ] Performance exceeds requirements by 20%+
- [ ] Additional protocol examples
- [ ] Debug/profiling tools
- [ ] Advanced stress tests

## Next Steps

After Phase 1 completion:
1. **Phase 2**: Core Business Layer implementation (10 modules)
2. **Phase 3**: Business Layer implementation (9 modules)
3. **Phase 4**: Optimization and production hardening

## Timeline Estimate

- **Total Duration**: 16 weeks (4 months)
- **Team Size**: 2-3 developers
- **Milestones**:
  - Week 8: STL foundation complete (Phase 1.1-1.4)
  - Week 12: STL complete (Phase 1.1-1.7)
  - Week 16: Phase 1 complete (STL + Engine)

## Resources

- **Design Docs**: docs/modules/ (all 62 module design docs)
- **Architecture**: docs/module-architecture.md
- **Standards**: docs/coding-standards.md
- **Project Wiki**: (to be created)
- **Issue Tracker**: (GitHub issues)
