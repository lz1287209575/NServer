# NServer - High-Performance Game Server Framework

A modern, cross-platform game server framework built in C20, implementing a strict four-layer architecture for maximum performance, modularity, and maintainability.

## Architecture

NServer is organized into four strict layers:

```
┌─────────────────────────────────────────────────────────┐
│                    Business Layer                     │
│  (Script Integration, Game Logic)                    │
└─────────────────────────────────────────────────────────┘
                         │ depends on
                         ▼
┌─────────────────────────────────────────────────────────┐
│                Core Business Layer                  │
│  (Game Server Core, Player Management)                │
└─────────────────────────────────────────────────────────┘
                         │ depends on
                         ▼
┌─────────────────────────────────────────────────────────┐
│                   Engine Layer                         │
│  (Async Networking, Event Loop, Protocol)           │
└─────────────────────────────────────────────────────────┘
                         │ depends on
                         ▼
┌─────────────────────────────────────────────────────────┐
│              Standard Library Layer                    │
│  (Data Structures, Concurrency, Timers, etc.)       │
└─────────────────────────────────────────────────────────┘
```

## Quick Start

### Building NServer

```bash
# Create build directory
mkdir build && cd build

# Configure with CMake
cmake ..

# Build (Release)
cmake --build . --config Release

# Install (optional)
cmake --install . --config Release
```

### Running Tests

```bash
# Build tests
cmake --build . --config Release
cmake --build . --target tests

# Run all tests
./build/bin/tests

# Run specific test
./build/bin/tests --test=platform
```

### Running NServer

```bash
# Start server
./build/bin/nserver

# Start with custom config
./build/bin/nserver --config /path/to/config.json
```

## Project Structure

```
NServer/
├── CMakeLists.txt              # CMake configuration
├── README.md                    # This file
├── docs/                        # Documentation
│   ├── architecture.md           # Overall architecture
│   ├── module-architecture.md   # Module design (62 modules)
│   ├── coding-standards.md      # Code standards
│   └── modules/                  # Module design docs
│       ├── stdlib/              # 52 STL modules
│       ├── engine/              # 10 Engine modules
│       ├── core/                # Core Business modules
│       └── business/            # Business modules
├── src/                         # Source code
│   ├── stdlib/                  # Standard Library Layer (52 modules)
│   │   ├── include/           # Header files
│   │   └── src/               # Implementation files
│   ├── engine/                  # Engine Layer (10 modules)
│   │   ├── include/
│   │   ├── src/
│   │   └── protocols/          # Protocol definitions
│   ├── core/                    # Core Business Layer
│   │   ├── include/
│   │   └── src/
│   └── business/                # Business Layer
│       ├── include/
│       ├── src/
│       └── scripts/             # Script bindings
├── tests/                        # Tests
│   ├── unit/                    # Unit tests
│   ├── integration/             # Integration tests
│   └── protocol/                # Protocol test tools
├── client_example/              # Example client
│   ├── src/
│   └── protocols/              # Protocol definitions
├── scripts/                     # Script language bindings
│   ├── lua/
│   ├── python/
│   └── js/
├── build/                       # Build output
│   ├── include/
│   ├── lib/
│   └── bin/
├── docs/                        # Generated API docs
└── logs/                        # Log files
```

## Module Summary

### Standard Library Layer (52 modules)

**Platform & Infrastructure**:
- Platform, Logger, String

**Data Structures**:
- HashMap, ArrayList, LinkedList, PriorityQueue, BitSet, ByteBuffer

**Memory Management**:
- MemoryAllocator, MemoryPool, ArenaAllocator, BufferPool, ObjectPool

**Concurrency**:
- Mutex, Semaphore, Condition, Thread, Atomic, ThreadPool, LockFreeQueue, WorkStealingPool

**Object-Oriented**:
- NObject, NClass, NInterface, VirtualTable

**Reflection**:
- Reflection, TypeInfo, FieldInfo, MethodInfo

**Async Tasks**:
- AsyncTask, Promise, Future, TaskScheduler

**Coroutines**:
- Coroutine, CoroutineContext, CoroutineScheduler, Channel, WaitGroup

**Timers**:
- Timer, TimerHeap, TimerWheel, TimerManager, RecurringTimer, DeadlineTimer, TimerQueue, Stopwatch, DelayQueue, MinHeap

### Engine Layer (10 modules)

- EventLoop, AsyncNetwork, ConnectionManager, Socket, IOEvent, IOUring, WinSock, ProtocolCodec, ProtocolTestInterface, MessageFactory

### Core Business Layer (10 modules)

- SessionManager, Session, PlayerManager, Player, GameManager, RoomManager, Room, MessageDispatcher, MessageHandler, BroadcastManager

### Business Layer (9 modules)

- ScriptEngine, ScriptBinding, LuaBinding, PythonBinding, JsBinding, GameLogic, PlayerController, NPCController, EventHandlers, CallbackManager

## Design Principles

### Four-Layer Architecture
- Strict layer separation with no circular dependencies
- Each layer only depends on layers below it
- Clear interfaces for upward dependencies

### Cross-Platform Compatibility
- All code written in standard C20
- Platform-specific code isolated to `platform.h`
- Supports Windows, Linux, macOS

### Self-Developed Async Networking
- Custom async network layer following ASIO-style patterns
- No third-party network libraries in core layer

### Protocol Testability
- All network protocols expose programmatic test interfaces
- Clientless protocol testing enabled

### Generic Script Language Support
- Script layer abstracted to support multiple languages
- Lua, Python, JavaScript bindings available

### Rolling Log Persistence
- Logging configured with file rotation
- Configurable retention limits

## Performance Goals

- **10,000+ concurrent connections**
- **< 1ms average message processing latency**
- **< 10ms maximum message processing latency**
- **< 100MB memory overhead for 1,000 concurrent connections**
- **10,000+ concurrent timers with < 1ms firing accuracy**

## Coding Standards

- **Language**: C20 (ISO/IEC 9899:2024)
- **Naming**: snake_case for functions, PascalCase for types
- **Style**: Consistent formatting, clear documentation
- **Safety**: Memory-safe practices, validate pointers
- **Testing**: Test-driven development with >90% coverage

## Contributing

Contributions are welcome! Please:

1. Follow the coding standards in `docs/coding-standards.md`
2. Ensure all tests pass before submitting
3. Run static analysis and sanitizers
4. Update documentation as needed

## License

[To be determined]

## Version

1.0.0 - Phase 1 Foundation Implementation
