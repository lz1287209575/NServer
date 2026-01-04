---
id: 0003
title: coding-standards-document
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, coding-standards]
links:
  spec: N/A
  ticket: N/A
  adr: N/A
  pr: N/A
files:
  - path: docs/coding-standards.md
    action: created
tests: []
---

## Prompt

## User Input

```text
现在需要你创建一个代码设计规范
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

创建了完整的代码设计规范文档 `docs/coding-standards.md`，包含以下章节：

1. **概述** - 规范目的和适用范围
2. **代码组织原则** - 四层架构强制分层、目录结构
3. **命名约定** - 文件、类型、函数、变量、宏命名规范
4. **编码风格** - 缩进格式、空格使用、注释规范
5. **内存管理规范** - 缓冲池使用、防止内存泄漏、指针安全
6. **错误处理规范** - 错误码定义、错误处理模式、日志记录
7. **跨平台兼容性** - 平台抽象、编译器兼容、头文件保护
8. **协议与测试接口** - 协议定义、协议测试接口、协议测试工具
9. **脚本语言支持** - 脚本引擎抽象、脚本绑定
10. **性能规范** - 异步编程、缓冲区管理、算法复杂度
11. **测试规范** - 单元测试、集成测试
12. **构建规范** - CMake配置、编译选项
13. **代码审查检查清单** - 提交前检查项
14. **附录** - 完整模块实现示例

**核心要点**：
- 严格遵循四层架构（Business → Core Business → Engine → Standard Library）
- C99标准，跨平台兼容（Windows/Linux/macOS）
- 所有协议必须暴露测试接口（符合宪法IV）
- 脚本语言通用抽象层（符合宪法V）
- ASIO风格异步网络（符合宪法III）
- 内存通过BufferPool管理，避免泄漏
- K&R编码风格，4空格缩进

## Outcome

- ✅ Impact: Created comprehensive coding standards document aligned with constitution
- 🧪 Tests: N/A (documentation)
- 📁 Files: docs/coding-standards.md created
- 🔁 Next prompts: Ready to begin implementation following established standards
- 🧠 Reflection: Standards document provides concrete guidance for all constitutional principles, ensuring consistent implementation across all layers

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
