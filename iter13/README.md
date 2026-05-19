# iter13: Vim 兼容插件加载器 — 测试先行

## 测试的接口

### `vim_plugin_def_init(VimPluginDef *def)`

| 项目 | 说明 |
|------|------|
| 入参 | `def` - VimPluginDef 实例 |
| 出参 | void |
| 效果 | 清零全部状态：rule_count=0, group_count=0, filetype="" |
| 模块 | **Vim Plugin Loader / Def** |
| 角色 | VimPluginDef 生命周期起点，对应一个 .vim 文件的解析容器 |

### `vim_parse_syntax_keyword(VimPluginDef *def, const char *line)`

| 项目 | 说明 |
|------|------|
| 入参 | `def`-定义, `line`-如 `"syntax keyword cStatement if else while"` |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 解析 `syntax keyword` 行，添加 VIM_RULE_KEYWORD 规则到 def |
| 模块 | **Vim Plugin Loader / Parse** |
| 角色 | 对应 vim 的 `syntax keyword` 命令解析 |

### `vim_parse_syntax_match(VimPluginDef *def, const char *line)`

| 项目 | 说明 |
|------|------|
| 入参 | `def`-定义, `line`-如 `"syntax match cNumber /\\d\\+/"` |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 解析 `syntax match` 行，添加 VIM_RULE_MATCH 规则到 def |
| 模块 | **Vim Plugin Loader / Parse** |
| 角色 | 对应 vim 的 `syntax match` 命令解析 |

### `vim_parse_syntax_region(VimPluginDef *def, const char *line)`

| 项目 | 说明 |
|------|------|
| 入参 | `def`-定义, `line`-如 `"syntax region cComment start=/\/*\// end=/\*\//"` |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 解析 `syntax region` 行，添加 VIM_RULE_REGION 规则到 def |
| 模块 | **Vim Plugin Loader / Parse** |
| 角色 | 对应 vim 的 `syntax region` 命令解析 |

### `vim_parse_highlight(VimPluginDef *def, const char *line)`

| 项目 | 说明 |
|------|------|
| 入参 | `def`-定义, `line`-如 `"hi cStatement ctermfg=red cterm=bold"` |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 解析 `hi` 高亮组定义，添加 VimHiGroup 到 def |
| 模块 | **Vim Plugin Loader / Parse** |
| 角色 | 对应 vim 的 `highlight` 命令解析 |

### `vim_generate_vim_file(VimPluginDef *def, const char *path)`

| 项目 | 说明 |
|------|------|
| 入参 | `def`-定义, `path`-输出文件路径 |
| 出参 | `int` - 1=成功, 0=失败 |
| 效果 | 将 VimPluginDef 写入 .vim 文件，含 vim 兼容头(`if exists("b:current_syntax")`)和尾(`let b:current_syntax = "c"`) |
| 模块 | **Vim Plugin Loader / Generate** |
| 角色 | 生成真实 vim 可 source 的语法文件 |

### `vim_plugin_register_from_def(PluginManager *pm, VimPluginDef *def)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `def`-VimPluginDef |
| 出参 | `int` - 插件索引(>=0成功) |
| 效果 | 将 VimPluginDef 中的规则转化为 Plugin 回调，注册到 PluginManager |
| 模块 | **Vim Plugin Loader / Register** |
| 角色 | 桥接 vim 插件定义到 Plugin Manager 的 C 回调机制 |

### `vim_load_plugin_file(PluginManager *pm, const char *path)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `path`-.vim 文件路径 |
| 出参 | `int` - 注册的插件数(>=0) |
| 效果 | 逐行解析 .vim 文件，调用 parse_* 函数，再 register_from_def |
| 模块 | **Vim Plugin Loader / Load** |
| 角色 | 对应 vim 的 `:source plugin.vim` |

### `vim_load_plugin_dir(PluginManager *pm, const char *dirpath)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `dirpath`-插件目录 |
| 出参 | `int` - 加载的插件数 |
| 效果 | 扫描目录下所有 .vim 文件并逐个 load_plugin_file |
| 模块 | **Vim Plugin Loader / Load** |
| 角色 | 对应 vim 启动时加载 `~/.vim/plugin/*.vim` |

### `vim_load_syntax_dir(PluginManager *pm, const char *dirpath, const char *filetype)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `dirpath`-syntax 目录, `filetype`-文件类型 |
| 出参 | `int` - 加载的插件数 |
| 效果 | 加载 `dirpath/{filetype}.vim` |
| 模块 | **Vim Plugin Loader / Load** |
| 角色 | 对应 vim 按 filetype 加载 `syntax/{ft}.vim` |

### `vim_plugin_auto_load(PluginManager *pm)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器 |
| 出参 | `int` - 加载的插件数(>=0) |
| 效果 | 自动扫描 `~/.vim/plugin/` 目录加载插件 |
| 模块 | **Vim Plugin Loader / Auto Load** |
| 角色 | 对应 vim 启动时的 `runtime! plugin/*.vim` |

## 测试用例清单 (15个)

| 用例 | 验证点 |
|------|--------|
| `def_init` | VimPluginDef 初始化状态正确 |
| `parse_syntax_keyword` | 解析 syntax keyword (cStatement) |
| `parse_syntax_keyword_type` | 解析 syntax keyword (cType) |
| `parse_syntax_match` | 解析 syntax match (cNumber) |
| `parse_syntax_match_string` | 解析 syntax match (cString) |
| `parse_syntax_region` | 解析 syntax region (cComment) |
| `parse_highlight` | 解析 hi (ctermfg) |
| `parse_highlight_bold` | 解析 hi (ctermfg + cterm=bold) |
| `generate_vim_file` | 生成 .vim 文件内容正确 |
| `generate_vim_file_is_vim_compatible` | 生成文件含 vim 兼容头尾 |
| `register_from_def` | VimPluginDef 注册到 PluginManager |
| `load_plugin_file` | 从 .vim 文件加载插件 |
| `load_plugin_dir` | 从目录批量加载插件 |
| `load_syntax_dir` | 按 filetype 加载 syntax 文件 |
| `auto_load` | 自动加载 ~/.vim/plugin/ |

### 模块依赖图

```
┌─────────────────────┐     ┌───────────────────┐
│  plugin_manager.c   │     │ c_syntax_plugin.c │
│  (Plugin Manager)   │     │ (C Syntax Plugin) │
└──────────┬──────────┘     └─────────┬─────────┘
           │                          │
           │ plugin_register()        │ c_plugin_match()
           │                          │
           ▼                          │
┌─────────────────────────────────┐   │
│  vim_plugin_loader.c            │◄──┘
│  (Vim Plugin Loader)            │
│  - 解析 .vim 文件               │
│  - 生成 .vim 文件               │
│  - 自动加载目录扫描             │
└─────────────────────────────────┘
```

### 在整体架构中的角色

Vim Plugin Loader 是**插件系统的 vim 兼容层**，实现了 .vim 文件的解析、生成和自动加载。它依赖 Plugin Manager 的注册接口和 C Syntax Plugin 的匹配回调，使编辑器能够加载标准 vim 格式的语法插件文件。此迭代定义了 VimPluginDef 数据结构和全套 parse/generate/load API，是插件与主程序物理分离的基础。