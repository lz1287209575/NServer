# Implementation Plan: [FEATURE]

**Branch**: `[###-feature-name]` | **Date**: [DATE] | **Spec**: [link]
**Input**: Feature specification from `/specs/[###-feature-name]/spec.md`

**Note**: This template is filled in by the `/sp.plan` command. See `.specify/templates/commands/plan.md` for the execution workflow.

## Summary

[Extract from feature spec: primary requirement + technical approach from research]

## Technical Context

**Language/Version**: C20 (ISO/IEC 9899:2024, Standard C only, no platform-specific APIs)  
**Primary Dependencies**: Self-developed async network layer (ASIO-style), no third-party network libs  
**Storage**: [if applicable, e.g., files, custom data structures or N/A]  
**Testing**: Protocol test interfaces exposed for all network communications; unit/integration tests as specified  
**Target Platform**: Windows, Linux, macOS (cross-platform)  
**Compilers**: GCC, Clang, MSVC compatible  
**Project Type**: C game server framework with client example  
**Performance Goals**: [domain-specific, e.g., concurrent connections, latency requirements or NEEDS CLARIFICATION]  
**Constraints**: Four-layer architecture (Standard Library → Engine → Core Business → Business); Rolling log persistence; Generic script language support  
**Scale/Scope**: [domain-specific, e.g., 10k concurrent connections, 100+ protocol types or NEEDS CLARIFICATION]

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- [ ] **I. Four-Layer Architecture**: Does the design respect strict layer separation (Standard Library → Engine → Core Business → Business)? Are there any circular dependencies?
- [ ] **II. Cross-Platform Compatibility**: Is all code standard C with no platform-specific APIs? Will it compile on Windows, Linux, macOS with GCC/Clang/MSVC?
- [ ] **III. Self-Developed Async Networking**: Is the network layer self-developed following ASIO-style patterns? Are third-party network libraries avoided in core layer?
- [ ] **IV. Protocol Testability**: Are all network protocols exposing programmatic test interfaces? Can protocols be tested without a running client?
- [ ] **V. Generic Script Language Support**: Is the script layer abstracted to support multiple languages (Lua, Python, JavaScript)? Is business logic prioritized for script implementation?
- [ ] **VI. Rolling Log Persistence**: Is logging configured with file rotation and retention limits? Are critical operations logged appropriately?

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
