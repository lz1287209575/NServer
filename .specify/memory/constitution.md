# GameServer Framework Constitution

## Core Principles

### I. Four-Layer Architecture
The codebase MUST be organized into four distinct layers: Standard Library Layer, Engine Layer, Core Business Layer, and Business Layer. Each layer MUST only depend on layers below it and expose clear interfaces upward. No circular dependencies allowed.

Rationale: Strict layering ensures modularity, testability, and clear separation of concerns, making the framework extensible and maintainable.

### II. Cross-Platform Compatibility
All code MUST be written in standard C with no platform-specific APIs. The framework MUST support Windows, Linux, and macOS. Compilation MUST be compatible with GCC, Clang, and MSVC.

Rationale: Cross-platform support maximizes deployment flexibility and developer accessibility without platform lock-in.

### III. Self-Developed Async Networking
Network layer MUST be self-developed following ASIO-style asynchronous I/O patterns. Event-driven architecture with clear protocol interfaces. No third-party network libraries in core layer.

Rationale: Self-developed network layer ensures full control, eliminates external dependencies, and aligns with ASIO's proven async patterns while maintaining framework ownership.

### IV. Protocol Testability
All network protocols MUST expose programmatic test interfaces. Protocol testing MUST be possible without a running client. Test tools and utilities MUST be provided for manual/automated protocol validation.

Rationale: Testable protocols enable parallel development of server and client tools, accelerate debugging, and ensure contract correctness before client integration.

### V. Generic Script Language Support
Script layer MUST provide abstraction to support multiple script languages (Lua, Python, JavaScript, etc.). Business logic SHOULD prioritize script implementation over C code where performance allows.

Rationale: Generic script abstraction enables business layer flexibility, reduces compilation cycles, and allows developers to choose preferred scripting languages.

### VI. Rolling Log Persistence
Logging system MUST implement rolling file rotation with configurable size and retention limits. Critical operations MUST be logged with appropriate levels. Logs MUST support both file output and optional console output.

Rationale: Rolling logs prevent disk exhaustion while preserving historical data for debugging and auditing.

## Development Standards

### Code Style
- Pure C language (C20 standard)
- Consistent naming conventions across layers
- Clear function and module documentation
- Memory-safe practices (avoid leaks, validate pointers)

### Build System
- Cross-platform build configuration (CMake or similar)
- Separate build targets for each layer
- Client example as separate build target
- Script bindings as optional components

## Governance

### Amendment Process
- Constitution changes require documented rationale and approval
- Major principle changes require migration plan for existing code
- Version MUST follow semantic versioning (MAJOR.MINOR.PATCH)
- All pull requests must verify compliance with current constitution

### Compliance Review
- Code reviews must validate layer separation
- Protocol changes must update test interfaces
- Cross-platform compatibility must be verified on supported platforms
- Script language additions must not break existing bindings

**Version**: 1.1.0 | **Ratified**: 2026-01-02 | **Last Amended**: 2026-01-02

<!--
Sync Impact Report:
- Version change: 1.0.0 → 1.1.0 (MINOR: updated language standard from C99 to C20)
- Modified principles: N/A (principles unchanged)
- Modified sections: Development Standards (Code Style: C99 → C20)
- Added sections: N/A
- Removed sections: N/A
- Templates requiring updates:
  - ✅ .specify/templates/plan-template.md (updated with C20)
  - ✅ .specify/templates/spec-template.md (updated with C20)
  - ✅ .specify/templates/tasks-template.md (updated with C20)
- Follow-up TODOs: None
-->
