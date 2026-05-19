# iter3: 插入模式

## 测试的接口

### `handle_insert(Editor *e, int ch)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `ch` - 按键ASCII码 |
| 出参 | 无(void)，修改buffer内容/光标/模式 |
| 效果 | Insert模式输入处理：可打印字符插入、Backspace删除/行合并、Enter换行分割、Tab插入4空格、ESC回Normal |
| 模块 | **Core / Insert Mode Handler** |
| 角色 | 文本输入的核心路径，用户内容创作的唯一入口 |

### `handle_normal` 的插入模式进入分支 (i/I/a/A/o/O/s/S/cc)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `ch` - 命令键 |
| 出参 | 无(void)，切换mode=INSERT并调整光标 |
| 效果 | i=当前位置插入, I=行首插入, a=后一位插入, A=行尾追加, o=下方开新行, O=上方开新行, s=替换当前字符, S=替换整行, cc=替换整行 |
| 模块 | **Core / Normal Mode Handler → Insert Mode** |
| 角色 | Normal→Insert的转换门控，每种方式有不同的光标定位语义 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `insert_i_basic` | i进入插入并输入单字符 |
| `insert_multiple_chars` | 连续输入多个字符 |
| `insert_esc_to_normal` | ESC退出Insert回Normal |
| `insert_a_append` | a在光标后追加 |
| `insert_A_append_end` | A在行尾追加 |
| `insert_I_at_beginning` | I在行首插入 |
| `insert_o_open_below` | o在下方开新行 |
| `insert_O_open_above` | O在上方开新行 |
| `insert_backspace_delete_char` | Backspace删除字符 |
| `insert_newline_split` | Enter换行分割 |
| `insert_backspace_join_lines` | Backspace在行首合并上一行 |
| `insert_s_substitute` | s替换当前字符并进入Insert |
| `insert_S_substitute_line` | S替换整行并进入Insert |
| `insert_cc_change_line` | cc替换整行并进入Insert |
| `mode_starts_normal` | 初始模式为Normal |
| `mode_i_to_insert` | i切换到Insert |
| `mode_colon_to_command` | :切换到Command |
| `mode_cmd_enter_to_normal` | 命令回车回Normal |
| `mode_cmd_esc_to_normal` | 命令ESC回Normal |
