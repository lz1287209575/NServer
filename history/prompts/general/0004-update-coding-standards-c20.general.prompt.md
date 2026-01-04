---
id: 0004
title: update-coding-standards-c20
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, c20, coding-standards]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: docs/coding-standards.md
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

已更新 `docs/coding-standards.md`，将语言标准从C99升级到C20：

**更新内容**：

1. **概述章节**：
   - 添加技术标准说明：C20 (ISO/IEC 9899:2024)
   - 指定编译器支持：GCC 10+, Clang 10+, MSVC 2022+

2. **第6.2节 编译器兼容**：
   - 更改为"使用标准C20特性"

3. **第6.3节 头文件保护**：
   - 新增C20优先使用 `#pragma once`
   - 保留传统宏保护作为兼容性选项

4. **第6.4节 C20特性使用**（新增章节）：
   - `#pragma once` - 头文件包含保护
   - `[[nodiscard]]` - 标记不应忽略返回值的函数
   - `const` 初始化 - 使用const修饰常量
   - `_Static_assert` - 编译时断言
   - `_Generic` - 类型泛型选择
   - 提供C20特性使用示例代码

5. **第11.1节 CMake配置**：
   - 更新 `set(C_STANDARD 99)` 为 `set(C_STANDARD 20)`

6. **附录B 参考资源**：
   - 更新为"C20标准文档 (ISO/IEC 9899:2024)"

**C20优势**：
- 更好的类型安全（`[[nodiscard]]`）
- 编译时检查增强（`_Static_assert`）
- 更简洁的语法（`#pragma once`）
- 现代化的标准库支持
- 与现代编译器更好的兼容性

## Outcome

- ✅ Impact: Updated coding standards from C99 to C20 for better language features and modern compiler support
- 🧪 Tests: N/A (documentation update)
- 📁 Files: docs/coding-standards.md updated
- 🔁 Next prompts: None - ready for implementation with C20 standard
- 🧠 Reflection: C20 provides better type safety, compile-time checks, and modern syntax while maintaining cross-platform compatibility

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
