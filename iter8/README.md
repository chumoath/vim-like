# iter8: 插件管理器 API 设计 + 测试编写

## 测试的接口

### `plugin_mgr_init(PluginManager *pm)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm` - 插件管理器实例 |
| 出参 | void |
| 效果 | 清零全部状态：count=0, filetype="", syntax="", active_plugin=-1 |
| 模块 | **Plugin / Manager** |
| 角色 | 插件系统生命周期起点，对应vim的`:set noplugin`重置 |

### `plugin_register(PluginManager *pm, name, filetype, match_fn, syntax_fn)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `name`-插件名, `filetype`-文件类型, `match`-匹配函数, `syntax_fn`-高亮回调 |
| 出参 | `int` - 插件索引(>=0成功, -1满) |
| 效果 | 注册插件到管理器数组，默认enabled=1 |
| 模块 | **Plugin / Manager** |
| 角色 | 对应vim的`~/.vim/plugin/`加载机制，每个.vim文件相当于一次register |

### `plugin_detect_filetype(PluginManager *pm, filename, first_line)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `filename`-文件名, `first_line`-首行内容(shebang检测) |
| 出参 | `int` - 匹配的插件索引(-1无匹配) |
| 效果 | 遍历已注册插件调用match回调，设置filetype和active_plugin |
| 模块 | **Plugin / FileType Detection** |
| 角色 | 对应vim的`autocmd BufReadPost *`自动检测filetype |

### `plugin_set_filetype(pm, ft)` / `plugin_set_syntax(pm, syn)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `ft`/`syn` - 文件类型/语法名 |
| 出参 | void |
| 效果 | 手动设置filetype/syntax，set_filetype同时查找匹配插件 |
| 模块 | **Plugin / FileType** |
| 角色 | 对应vim的`:set filetype=c`和`:set syntax=c` |

### `plugin_highlight_line(pm, line, line_num, hl)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `line`-行内容, `line_num`-行号, `hl`-输出高亮段数组 |
| 出参 | void(通过hl返回结果) |
| 效果 | 调用active_plugin的syntax_line回调，填充HlSegment数组 |
| 模块 | **Plugin / Syntax Highlight** |
| 角色 | 对应vim的`syntax match`规则执行，UI层逐行调用获取高亮信息 |

### `plugin_enable(pm, name)` / `plugin_disable(pm, name)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `name`-插件名 |
| 出参 | `int` - 0成功, -1未找到 |
| 效果 | 设置插件enabled标志 |
| 模块 | **Plugin / Manager** |
| 角色 | 对应vim的`:EnablePlugin`/`:DisablePlugin`（自定义扩展） |

## 测试用例清单

| 用例 | 验证点 |
|------|--------|
| `pm_init` | 初始化状态正确 |
| `pm_register_one` | 注册单个插件 |
| `pm_register_multiple` | 注册多个插件 |
| `pm_register_overflow` | 超过MAX_PLUGINS返回-1 |
| `pm_detect_by_filename` | 按文件名自动检测filetype |
| `pm_detect_no_match` | 无匹配时filetype为空 |
| `pm_set_filetype` | 手动设置filetype并激活插件 |
| `pm_set_filetype_unknown` | 设置未知ft时active_plugin=-1 |
| `pm_set_syntax` | 手动设置syntax |
| `pm_highlight_line` | 高亮回调正确返回HlSegment |
| `pm_highlight_no_plugin` | 无活跃插件时返回空高亮 |
| `pm_enable_disable` | 启用/禁用插件 |
| `pm_disable_not_found` | 禁用不存在插件返回-1 |
| `pm_find` | 按名称查找插件 |
| `pm_highlight_disabled_plugin` | 禁用插件后高亮返回空 |
| `hl_kind_name_basic` | HlKind枚举转字符串 |

### 模块依赖图

```
┌─────────────────────┐
│  plugin_manager.c   │  ← 独立模块，无外部依赖
│  (Plugin Manager)   │
└──────────┬──────────┘
           │
           │ 被以下模块依赖:
           ├── editor_core.c      (调用 plugin_mgr_init / plugin_register / plugin_detect_filetype / plugin_highlight_line)
           ├── c_syntax_plugin.c  (调用 plugin_register 注册自身)
           └── vim_plugin_loader.c (调用 plugin_register 注册 .vim 插件)
```

### 在整体架构中的角色

Plugin Manager 是整个插件系统的**基础设施层**。它提供插件注册、filetype 检测、高亮调度的核心 API，是所有上层模块（C 语法插件、Vim 插件加载器、编辑器核心）的依赖基础。对应 vim 中 `:set filetype` / `:set syntax` / `autocmd` 的底层机制。
