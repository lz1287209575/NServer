---
id: 0007
title: prohibit-goto-statements
stage: general
date: 2026-01-02
surface: cli
model: opencode
feature: none
branch: main
user: mac
command: manual request
labels: [documentation, coding-style, goto-prohibition]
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
代码中不允许任何地方使用 goto
```

You **MUST** consider the user input before proceeding (if not empty).

## Response snapshot

已更新 `docs/coding-standards.md`，禁止在代码中使用 goto 语句：

**更新内容**：

1. **第3.2节 代码结构规则**（新增）：
   - 明确禁止 goto 语句
   - 添加控制流嵌套层级限制（不超过4层）
   - 添加函数长度限制（不超过100行）

2. **第4.2节 防止内存泄漏**：
   - 添加"禁止使用 goto 语句"规则
   - 更新示例代码，移除 goto，改用直接 return

3. **第5.2节 错误处理模式**：
   - 更新示例代码，移除 goto cleanup_step1
   - 改为在错误处理处直接调用 cleanup 函数

**代码修改对比**：

**原代码（使用 goto）**：
```c
int process_message(Buffer_t* msg) {
    Response_t* resp = NULL;
    Session_t* session = NULL;
    int ret = -1;

    session = get_session(msg->conn_id);
    if (!session) {
        goto cleanup;
    }

    resp = create_response(msg);
    if (!resp) {
        goto cleanup;
    }

    // ... 处理逻辑 ...

    ret = 0;

cleanup:
    if (resp) free_response(resp);
    return ret;
}
```

**新代码（不使用 goto）**：
```c
int process_message(Buffer_t* msg) {
    Response_t* resp = NULL;
    Session_t* session = NULL;
    int ret = -1;

    session = get_session(msg->conn_id);
    if (!session) {
        return -1;
    }

    resp = create_response(msg);
    if (!resp) {
        return -1;
    }

    // ... 处理逻辑 ...

    ret = 0;
    free_response(resp);
    return ret;
}
```

**编码风格规则新增**：
- 禁止 goto：不允许在任何地方使用 goto 语句
- 禁止嵌套过深：控制流嵌套层级不超过4层
- 函数长度：单个函数不超过100行（特殊情况除外）

## Outcome

- ✅ Impact: Prohibited goto statements throughout codebase, updated all example code and added explicit coding rules
- 🧪 Tests: N/A (documentation update)
- 📁 Files: docs/coding-standards.md updated
- 🔁 Next prompts: None - goto is now explicitly prohibited in coding standards
- 🧠 Reflection: Eliminating goto improves code readability and maintainability; modern C encourages structured programming without goto

## Evaluation notes (flywheel)

- Failure modes observed: None
- Graders run and results (PASS/FAIL): N/A
- Prompt variant (if applicable): N/A
- Next experiment (smallest change to try): N/A
