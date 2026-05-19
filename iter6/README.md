# iter6: 撤销

## 测试的接口

### `undo_push(Editor *e)` (static)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 创建当前buffer+光标的完整快照压入undo栈；栈满时丢弃最旧快照(FIFO) |
| 模块 | **Core / Undo** |
| 角色 | 每次修改操作前的快照保存点，undo_pop的逆操作数据源 |

### `undo_pop(Editor *e)` (static, 通过u键触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | `int` - 1=成功撤销, 0=栈空无法撤销 |
| 效果 | 弹出栈顶快照，恢复buffer全部行/光标位置，设置modified=1 |
| 模块 | **Core / Undo** |
| 角色 | u命令核心实现，用户纠错的唯一手段 |

### `snapshot_create(Editor *e)` / `snapshot_free(UndoSnapshot *s)` (static)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 / `s` - 快照指针 |
| 出参 | `UndoSnapshot` / void |
| 效果 | 深拷贝buffer全部行+光标位置 / 释放快照全部内存 |
| 模块 | **Core / Undo** |
| 角色 | undo栈的存储单元，保证快照与当前buffer完全独立 |

## 撤销粒度策略

| 操作类型 | 撤销粒度 | 实现方式 |
|----------|----------|----------|
| Insert模式整个会话 | 一次u撤销全部输入 | 进入Insert时push，insert_undo_done=1阻止重复push |
| dd/x/X/p/P/J/r/~ | 每次操作一个undo单元 | 操作前调用undo_push |
| :%s替换 | 一次u撤销全部替换 | 执行前调用undo_push |
| s/S/cc | 进入Insert前push一次 | 同Insert会话策略 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `undo_insert_char` | 撤销Insert输入 |
| `undo_dd` | 撤销dd删除行 |
| `undo_x` | 撤销x删除字符 |
| `undo_paste` | 撤销p粘贴 |
| `undo_replace` | 撤销r替换 |
| `undo_join` | 撤销J合并行 |
| `undo_tilde` | 撤销~大小写切换 |
| `undo_empty_stack` | 空栈时u提示错误 |
| `undo_multiple` | 连续多次撤销 |
| `undo_insert_session_atomic` | Insert会话作为原子操作撤销 |
| `undo_o_insert` | 撤销o开行+输入 |
| `undo_substitute` | 撤销:%s替换 |
| `undo_dw` | 撤销dw删除单词 |
| `undo_S` | 撤销S替换整行 |
| `undo_cc` | 撤销cc替换整行 |
