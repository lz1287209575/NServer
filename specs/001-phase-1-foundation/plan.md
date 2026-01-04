# Implementation Plan: Phase 1 Foundation Implementation

**Branch**: `001-phase-1-foundation` | **Date**: 2026-01-02 | **Spec**: spec.md
**Input**: Feature specification from `/specs/001-phase-1-foundation/spec.md`

**Note**: This template is filled in by the `/sp.plan` command. See `.specify/templates/commands/plan.md` for the execution workflow.

## Summary

Implement the foundational Standard Library and Engine layers for a high-performance C game server framework. Primary requirement: Cross-platform build system supporting 10,000+ concurrent connections with < 10ms latency. Technical approach: CMake-based build system with strict C20 compliance, four-layer architecture, separate build targets per layer, optional script language bindings, and comprehensive test coverage.

## Technical Context

**Language/Version**: C20 (ISO/IEC 9899:2024, Standard C only, no platform-specific APIs)
**Primary Dependencies**: Self-developed async network layer (ASIO-style), no third-party network libs
**Storage**: In-memory data structures (custom allocators, pools, arenas)
**Testing**: Protocol test interfaces exposed for all network communications; unit/integration tests as specified
**Target Platform**: Windows, Linux, macOS (cross-platform)
**Compilers**: GCC, Clang, MSVC compatible
**Project Type**: C game server framework with client example
**Performance Goals**: 10,000+ concurrent connections, < 10ms latency; 10,000+ timers, < 1ms accuracy
**Constraints**: Four-layer architecture (Standard Library → Engine → Core Business → Business); Rolling log persistence; Generic script language support
**Scale/Scope**: 10,000+ concurrent connections, 52 STL modules + 10 Engine modules

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- [x] **I. Four-Layer Architecture**: Does the design respect strict layer separation (Standard Library → Engine → Core Business → Business)? Are there any circular dependencies?
- [x] **II. Cross-Platform Compatibility**: Is all code standard C with no platform-specific APIs? Will it compile on Windows, Linux, macOS with GCC/Clang/MSVC?
- [x] **III. Self-Developed Async Networking**: Is the network layer self-developed following ASIO-style patterns? Are third-party network libraries avoided in core layer?
- [x] **IV. Protocol Testability**: Are all network protocols exposing programmatic test interfaces? Can protocols be tested without a running client?
- [x] **V. Generic Script Language Support**: Is the script layer abstracted to support multiple languages (Lua, Python, JavaScript)? Is business logic prioritized for script implementation?
- [x] **VI. Rolling Log Persistence**: Is logging configured with file rotation and retention limits? Are critical operations logged appropriately?

## Project Structure

### Documentation (this feature)

```text
specs/[###-feature]/
├── plan.md              # This file (/sp.plan command output)
├── research.md          # Phase 0 output (/sp.plan command)
├── data-model.md        # Phase 1 output (/sp.plan command)
├── quickstart.md        # Phase 1 output (/sp.plan command)
├── contracts/           # Phase 1 output (/sp.plan command)
└── tasks.md             # Phase 2 output (/sp.tasks command - NOT created by /sp.plan)
```

### Source Code (repository root)
<!--
  ACTION REQUIRED: Replace the placeholder tree below with the concrete layout
  for this feature. Delete unused options and expand the chosen structure with
  real paths (e.g., apps/admin, packages/something). The delivered plan must
  not include Option labels.
-->

```text
src/
├── stdlib/              # Standard Library Layer (Platform abstractions, utilities)
│   ├── include/
│   └── src/
├── engine/              # Engine Layer (Core framework, async networking)
│   ├── include/
│   ├── src/
│   └── protocols/       # Protocol definitions + test interfaces
├── core/                # Core Business Layer (Game server core logic)
│   ├── include/
│   └── src/
└── business/            # Business Layer (Script integration, game logic)
    ├── include/
    └── src/
        └── scripts/     # Script language bindings (lua/, python/, js/)

client_example/          # Client example demonstrating protocol usage
├── src/
└── protocols/

tests/
├── unit/                # Unit tests
├── integration/         # Integration tests
└── protocol/            # Protocol test tools (clientless)

scripts/                 # Script language support
├── lua/
├── python/
└── js/

build/                   # Build output
docs/                    # Documentation
logs/                    # Rolling log files
```

**Structure Decision**: Four-layer architecture with strict separation. Protocol interfaces exposed in src/engine/protocols/ with dedicated test tools in tests/protocol/ for clientless testing. Script bindings organized by language in scripts/ directory.

## Complexity Tracking

> **Fill ONLY if Constitution Check has violations that must be justified**

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| [e.g., 4th project] | [current need] | [why 3 projects insufficient] |
| [e.g., Repository pattern] | [specific problem] | [why direct DB access insufficient] |
