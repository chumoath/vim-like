# iter7: 文件 I/O

## 测试的接口

### `editor_save(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例 |
| 出参 | `int` - 1=保存成功, 0=失败 |
| 效果 | 将buffer全部行写入filename文件(每行追加\n)；成功后modified=0；无文件名或打开失败时设置msg错误 |
| 模块 | **Core / File I/O** |
| 角色 | :w命令核心，文件持久化的唯一出口 |

### `editor_save_as(Editor *e, const char *name)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例; `name` - 新文件名 |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 设置filename=name后调用editor_save |
| 模块 | **Core / File I/O** |
| 角色 | :w {filename}命令核心，另存为功能 |

### `editor_load(Editor *e)`

| 项目 | 说明 |
|------|------|
| 入参 | `e` - 编辑器实例(filename已设置) |
| 出参 | 无(void) |
| 效果 | 从filename读取文件填充buffer；文件不存在则保持空buffer；空文件产生1行空行 |
| 模块 | **Core / File I/O** |
| 角色 | 编辑器启动时的文件加载，与editor_save形成完整的读写闭环 |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `file_save_and_load` | 保存后重新加载内容一致 |
| `file_save_multiline` | 多行文件保存/加载 |
| `file_save_no_name` | 无文件名保存报E32错误 |
| `file_save_as` | 另存为设置新文件名 |
| `file_load_nonexistent` | 加载不存在的文件保持空buffer |
| `file_save_clears_modified` | 保存后modified标志清零 |
| `file_load_empty_file` | 加载空文件产生1行空行 |
