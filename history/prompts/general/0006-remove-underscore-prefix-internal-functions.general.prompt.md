---
id: 0006
title: remove-underscore-prefix-internal-functions
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, naming-convention, internal-functions]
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
内部函数不要使用下划线开头
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已更新 `docs/coding-standards.md`，移除内部函数的下划线前缀：

**更新内容**：

1. **第2.3节 函数命名规范**：
   - 内部函数规范更新：`static` + `snake_case` + 可选下划线前缀 → `static` + `snake_case`
   - 删除了下划线前缀的示例代码
   - 所有内部函数统一使用 `static` + `snake_case`，不再支持下划线开头

**命名规则更新**：
- 公共函数：`snake_case`
- 内部函数：`static` + `snake_case`（无下划线前缀）
- 变量：`snake_case`
- 常量：`UPPER_SNAKE_CASE`
- 类型：`PascalCase_t`

所有函数（公共和内部）现在统一使用 `snake_case`，内部函数通过 `static` 关键字标识，不再需要下划线前缀来区分。

## Outcome

- ✅ Impact: Removed underscore prefix requirement for internal functions, maintaining consistent snake_case naming
- 🧪 Tests: N/A (documentation update)
- 📁 Files: docs/coding-standards.md updated
- 🔁 Next prompts: None - naming convention now consistently uses snake_case for all functions
- 🧠 Reflection: Unified naming convention simplifies code readability; static keyword provides sufficient scoping for internal functions

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
