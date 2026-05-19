# iter1: Buffer 操作

## 测试的接口

### `editor_init(Editor *e, const char *filename)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例指针; `filename` - 文件名(可为NULL) |
| 出参 | 无(void) |
| 效果 | 初始化编辑器全部状态：分配1行空buffer、光标置(0,0)、模式=NORMAL、撤销栈分配、剪贴板清空 |
| 模块 | **Core / Editor Lifecycle** |
| 角色 | 编辑器生命周期起点，所有操作的先决条件 |

### `editor_free(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例指针 |
| 出参 | 无(void) |
| 效果 | 释放全部undo快照、undo栈、buffer行数组 |
| 模块 | **Core / Editor Lifecycle** |
| 角色 | 编辑器生命周期终点，防止内存泄漏 |

### `buf_insert_line(FileBuffer *b, int at, const char *text)`

| 项目 | 说明 |
|------|------|
| 入参 | `b` - buffer指针; `at` - 插入行号; `text` - 行内容(可为NULL) |
| 出参 | 无(void) |
| 效果 | 在指定位置插入新行，后续行下移，`num_lines++`；容量不足时自动扩容 |
| 模块 | **Core / Buffer** |
| 角色 | 所有行级编辑操作(o/O/Enter/p)的底层支撑 |

### `buf_delete_line(FileBuffer *b, int at)`

| 项目 | 说明 |
|------|------|
| 入参 | `b` - buffer指针; `at` - 删除行号 |
| 出参 | 无(void) |
| 效果 | 删除指定行并释放内存，后续行上移；仅剩1行时清空而非删除 |
| 模块 | **Core / Buffer** |
| 角色 | dd/J/backspace跨行删除的底层支撑 |

### `buf_line_len(FileBuffer *b, int row)`

| 项目 | 说明 |
|------|------|
| 入参 | `b` - buffer指针; `row` - 行号 |
| 出参 | `int` - 行长度；无效行号返回0 |
| 效果 | 纯查询，无副作用 |
| 模块 | **Core / Buffer** |
| 角色 | 光标钳位、$命令、插入模式边界判断的基础 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `buf_init_empty` | 初始1行空内容 |
| `buf_init_filename` | 文件名正确存储 |
| `buf_insert_line_below` | o命令在下方插入空行 |
| `buf_insert_line_above` | O命令在上方插入空行 |
| `buf_delete_line_middle` | dd删除中间行 |
| `buf_delete_only_line` | dd删除唯一行→清空 |
| `buf_delete_first_line` | dd删除首行 |
| `buf_delete_last_line` | dd删除末行 |
| `buf_line_len_basic` | 正常行长度 |
| `buf_line_len_empty` | 空行长度为0 |
| `buf_line_len_invalid_row` | 越界行号返回0 |
