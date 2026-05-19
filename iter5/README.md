# iter5: 搜索与命令模式

## 测试的接口

### `search(Editor *e, const char *pattern, int dir)` (static, 通过/和?触发)

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `pattern` - 搜索串; `dir` - 1=向前, -1=向后 |
| 出参 | 无(void) |
| 效果 | 从当前行沿dir方向搜索，找到则移动光标到匹配位置；未找到则设置msg；记录到last_search供n/N使用 |
| 模块 | **Core / Search** |
| 角色 | /和?命令核心，n/N重复搜索的数据源 |

### `handle_command(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例(cmd_buf已填充命令串) |
| 出参 | 无(void) |
| 效果 | 解析并执行ex命令：q/q!/w/wq/x/w{file}/%s/old/new/[g]/未知命令报错 |
| 模块 | **Core / Command Mode Handler** |
| 角色 | 命令模式的执行引擎，:回车后的命令解释器 |

### `handle_command_mode(Editor *e, int ch)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `ch` - 按键 |
| 出参 | 无(void) |
| 效果 | Command模式输入处理：可打印字符追加到cmd_buf，Enter执行命令，ESC取消，Backspace删除 |
| 模块 | **Core / Command Mode Handler** |
| 角色 | 命令模式的输入收集器，与handle_command形成收集-执行两阶段 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `search_forward` | /向前搜索定位 |
| `search_n_next` | n重复搜索到下一个匹配 |
| `search_not_found` | 搜索不存在的模式提示错误 |
| `cmd_quit_unmodified` | :q退出未修改文件 |
| `cmd_quit_modified_refused` | :q拒绝退出已修改文件 |
| `cmd_quit_force` | :q!强制退出 |
| `cmd_substitute_first` | :%s替换首次出现 |
| `cmd_substitute_global` | :%s/g全局替换 |
| `cmd_unknown` | 未知命令报E492错误 |
| `cmd_save_no_filename` | 无文件名:w报E32错误 |
| `cmd_wq` | :wq保存并退出 |
