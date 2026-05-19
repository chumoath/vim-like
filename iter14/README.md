# iter14: Vim 兼容插件加载器实现

## 实现文件

| 文件 | 说明 |
|------|------|
| `vim_plugin_loader.c` | Vim 插件加载器完整实现 |
| `plugin_manager.c` | 插件管理器(复用) |
| `c_syntax_plugin.c` | C 语法插件(复用) |
| `editor_core.c` | 编辑器核心(复用) |

## 实现的接口

所有 iter13 定义的接口在本迭代完整实现，详见 iter13/README.md。

## 关键实现策略

| 函数 | 策略 |
|------|------|
| `vim_parse_syntax_keyword` | sscanf 解析 group + 关键词列表，逐个存入 keywords[] |
| `vim_parse_syntax_match` | sscanf 解析 group + 正则 pattern，存入 pattern 字段 |
| `vim_parse_syntax_region` | sscanf 解析 group + start/end/skip pattern |
| `vim_parse_highlight` | 解析 group + ctermfg/ctermbg/cterm=bold/italic/underline |
| `vim_generate_vim_file` | 写入 vim 兼容头 → syntax 规则 → hi 定义 → b:current_syntax 尾 |
| `vim_plugin_register_from_def` | 将 VimPluginDef 转化为 match/syntax_line 回调，调用 plugin_register |
| `vim_load_plugin_file` | 逐行读取 .vim 文件，按前缀分派到 parse_syntax_keyword/match/region/highlight |
| `vim_load_plugin_dir` | opendir/readdir 扫描 *.vim 文件 |
| `vim_plugin_auto_load` | 拼接 $HOME/.vim/plugin/ 路径，调用 load_plugin_dir |

## 测试结果

15/15 passed, 0 failed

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

iter14 是 iter13 定义的 Vim Plugin Loader 的**完整实现**。它将 vim 语法定义文件（.vim）解析为 VimPluginDef 结构，再桥接到 Plugin Manager 的 C 回调机制，实现了"vim 格式插件 → 编辑器内部插件"的转换。同时 `vim_generate_vim_file` 支持反向生成，使编辑器内置的 C 语法规则可以导出为标准 .vim 文件，实现双向兼容。