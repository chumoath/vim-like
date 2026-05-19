# iter4: 删除 / 复制 / 粘贴

## 测试的接口

### `delete_line(Editor *e, int count)` (static, 通过dd触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `count` - 删除行数 |
| 出参 | 无(void) |
| 效果 | 先yank当前行到剪贴板，再删除count行，光标钳位到合法行 |
| 模块 | **Core / Edit Operations** |
| 角色 | dd命令的核心实现，支持数字前缀如2dd |

### `yank_line(Editor *e, int count)` (static, 通过yy触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `count` - 复制行数 |
| 出参 | 无(void)，写入`e->clipboard` |
| 效果 | 将count行内容(以\n分隔)复制到剪贴板，设置`clipboard_is_lines=1` |
| 模块 | **Core / Edit Operations** |
| 角色 | yy命令的核心实现，为p/P提供行级粘贴数据源 |

### `paste_after(Editor *e)` / `paste_before(Editor *e)` (static, 通过p/P触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 行级剪贴板：在当前行下方(p)/上方(P)插入剪贴板各行；字符级剪贴板：在光标后(p)/前(P)插入 |
| 模块 | **Core / Edit Operations** |
| 角色 | p/P命令核心实现，与yy/dd形成完整的复制-粘贴闭环 |

### `delete_char(Editor *e)` (static, 通过x/Backspace触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 删除光标处字符，后续字符左移 |
| 模块 | **Core / Edit Operations** |
| 角色 | x命令和Insert模式Backspace的底层操作 |

### `join_line(Editor *e)` (static, 通过J触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 将下一行拼接到当前行末尾，删除下一行 |
| 模块 | **Core / Edit Operations** |
| 角色 | J命令核心实现 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `delete_x_char` | x删除光标处字符 |
| `delete_3x_chars` | 3x删除3个字符 |
| `delete_dd_line` | dd删除当前行 |
| `delete_2dd_lines` | 2dd删除2行 |
| `delete_dw_word` | dw删除单词(含尾随空格) |
| `delete_X_before_cursor` | X删除光标前字符 |
| `yank_yy_paste_p` | yy+p复制粘贴行 |
| `yank_yy_paste_P` | yy+P在上方粘贴 |
| `yank_2yy` | 2yy复制2行 |
| `replace_r_char` | r替换单字符 |
| `join_J_lines` | J合并两行 |
| `tilde_toggle_upper` | ~大写转小写 |
| `tilde_toggle_lower` | ~小写转大写 |
