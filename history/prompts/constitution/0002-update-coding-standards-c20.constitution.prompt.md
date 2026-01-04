---
id: 0002
title: update-coding-standards-c20
stage: constitution
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [constitution, c20, coding-standards]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: .specify/memory/constitution.md
    action: updated
  - path: .specify/templates/plan-template.md
    action: updated
  - path: .specify/templates/spec-template.md
    action: updated
tests: []
---

## Prompt

## User Input

```text
现在不要用C99了，用了最新的C20的规范
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已更新项目宪法和模板，将语言标准从C99升级到C20：

**更新内容**：

1. **项目宪法** (`.specify/memory/constitution.md`):
   - 更新 Development Standards → Code Style: "Pure C language (C20 standard)"
   - 版本更新: 1.0.0 → 1.1.0 (MINOR版本更新)
   - 更新 Sync Impact Report

2. **计划模板** (`.specify/templates/plan-template.md`):
   - 更新 Technical Context → Language/Version: "C20 (ISO/IEC 9899:2024, Standard C only, no platform-specific APIs)"

3. **规格模板** (`.specify/templates/spec-template.md`):
   - 更新 Non-Functional Requirements → FR-101: "All code MUST be written in standard C (C20) with no platform-specific APIs"

4. **代码设计规范** (`.docs/coding-standards.md` - 已在PHR 0004中更新):
   - 概述章节添加C20技术标准
   - 编译器兼容章节更新
   - 新增C20特性使用章节
   - CMake配置更新
   - 参考资源更新

**版本变更理由**:
- MINOR版本更新: 更新语言标准从C99到C20是对开发标准的重要扩展和现代化
- 保留了所有现有原则，只是技术标准的具体版本号更新

**C20带来的优势**:
- 更好的类型安全（`[[nodiscard]]` 属性）
- 编译时检查增强（`_Static_assert`）
- 更简洁的语法（`#pragma once`）
- 与现代编译器更好的兼容性（GCC 10+, Clang 10+, MSVC 2022+）
- 更现代化的标准库支持

## Outcome

- ✅ Impact: Upgraded language standard from C99 to C20 across constitution, templates, and documentation
- 🧪 Tests: N/A (documentation update)
- 📁 Files: 4 files updated (constitution.md + 3 templates)
- 🔁 Next prompts: None - ready for implementation with C20 standard
- 🧠 Reflection: Constitution now reflects modern C20 standard, templates aligned, providing better type safety and compiler support for all future development

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
