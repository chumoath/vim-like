# iter2: 光标移动

## 测试的接口

### `handle_normal(Editor *e, int ch)` — 移动类按键分支

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `ch` - 按键ASCII码 |
| 出参 | 无(void)，通过修改`e->row`/`e->col`产生效果 |
| 效果 | 根据ch执行对应Normal模式命令：h/j/k/l移动、w/b词跳、0/$行首尾、G/gg文件跳转、f/F字符查找、数字前缀 |
| 模块 | **Core / Normal Mode Handler** |
| 角色 | Normal模式下所有用户输入的核心分发器 |

### `clamp_cursor(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 将row钳位到[0, num_lines-1]；Normal模式col钳位到[0, line_len-1]，Insert模式col钳位到[0, line_len] |
| 模块 | **Core / Cursor** |
| 角色 | 每次操作后的安全网，防止光标越界 |

### `adjust_scroll(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | 无(void) |
| 效果 | 根据光标位置调整scroll_row/scroll_col，确保光标在可视区域内 |
| 模块 | **Core / Cursor** |
| 角色 | 视口滚动的核心逻辑，保证光标始终可见 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `move_h_left` | h左移1列 |
| `move_l_right` | l右移1列 |
| `move_j_down` | j下移1行 |
| `move_k_up` | k上移1行 |
| `move_h_clamp_zero` | h在col=0不越界 |
| `move_j_clamp_last_line` | j在末行不越界 |
| `move_w_word_forward` | w跳到下一词首 |
| `move_b_word_backward` | b跳到上一词首 |
| `move_0_line_start` | 0跳到行首 |
| `move_dollar_line_end` | $跳到行尾 |
| `move_caret_first_nonblank` | ^跳到首个非空字符 |
| `move_G_last_line` | G跳到文件末行 |
| `move_gg_first_line` | gg跳到文件首行 |
| `move_f_find_char` | f向前查找字符 |
| `move_F_find_char_back` | F向后查找字符 |
| `repeat_count_3j` | 数字前缀3j |
| `repeat_count_2k` | 数字前缀2k |
| `clamp_col_normal` | Normal模式col钳位 |
| `clamp_col_insert` | Insert模式col钳位 |
| `clamp_row_bounds` | row越界钳位 |
| `scroll_adjust_down` | 向下滚动调整 |
| `scroll_adjust_up` | 向上滚动调整 |
