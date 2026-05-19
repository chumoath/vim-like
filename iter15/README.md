# iter15: C .vim 插件生成 + vim 兼容验证

## 测试的接口

### `vim_generate_vim_file(VimPluginDef *def, const char *path)` (完整 C 语法)

| 项目 | 说明 |
|------|------|
| 入参 | `def`-含完整 C 语法规则的 VimPluginDef, `path`-输出路径 |
| 出参 | `int` - 1=成功 |
| 效果 | 生成包含所有 C 语法规则(keyword+match+region+hi)的 .vim 文件，含 vim 兼容头尾 |
| 模块 | **Vim Plugin Loader / Generate** |
| 角色 | 将内置 C 高亮规则导出为标准 vim 语法文件 |

### `vim_load_plugin_file(PluginManager *pm, const char *path)` (回载验证)

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `path`-生成的 .vim 文件路径 |
| 出参 | `int` - 注册的插件数(>0) |
| 效果 | 将生成的 .vim 文件重新加载回编辑器，验证 round-trip 正确性 |
| 模块 | **Vim Plugin Loader / Load** |
| 角色 | 验证生成→加载的闭环，确保 .vim 文件可被自身编辑器使用 |

### `plugin_highlight_line(PluginManager *pm, ...)` (端到端高亮)

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-已加载 .vim 插件的管理器, `line`-C 代码行 |
| 出参 | void(通过 hl 返回) |
| 效果 | 通过 .vim 加载的插件对 C 代码执行高亮，验证 HlSegment 输出正确 |
| 模块 | **Plugin / Syntax Highlight** |
| 角色 | 端到端验证：.vim 加载 → filetype 设置 → 高亮执行 |

### `vim_load_syntax_dir(PluginManager *pm, dir, filetype)` (自动加载)

| 项目 | 说明 |
|------|------|
| 入参 | `pm`-管理器, `dir`-syntax 目录, `filetype`-"c" |
| 出参 | `int` - 加载的插件数 |
| 效果 | 从 ./vimfiles/syntax/c.vim 按 filetype 加载语法文件 |
| 模块 | **Vim Plugin Loader / Auto Load** |
| 角色 | 对应 vim 的 `set syntax=c` 自动加载 syntax/c.vim |

## 测试用例清单 (6个)

| 用例 | 验证点 |
|------|--------|
| `generate_c_vim_plugin` | 生成完整 C 语法 .vim 文件(含 keyword/match/region/hi) |
| `vim_source_no_error` | 真实 vim 可 source 生成的 .vim 文件无报错 |
| `vim_source_sets_syntax` | 真实 vim source 后 b:current_syntax 正确设置 |
| `load_back_and_highlight` | 生成的 .vim 文件回载到编辑器并正确高亮 |
| `auto_load_from_vimfiles` | 从 ./vimfiles/syntax/ 自动加载 |
| `plugin_separate_from_main` | 插件与主程序物理分离：不同 PluginManager 实例互不影响 |

### 模块依赖图

```
┌─────────────────────┐     ┌───────────────────┐
│  plugin_manager.c   │     │ c_syntax_plugin.c │
│  (Plugin Manager)   │     │ (C Syntax Plugin) │
└──────────┬──────────┘     └─────────┬─────────┘
           │                          │
           ▼                          │
┌─────────────────────────────────┐   │
│  vim_plugin_loader.c            │◄──┘
│  (Vim Plugin Loader)            │
│  - 生成 /tmp/c.vim              │
│  - 回载 .vim → PluginManager    │
│  - 自动加载 ./vimfiles/syntax/  │
└──────────────┬──────────────────┘
               │
               ▼
     ┌─────────────────┐
     │ /tmp/c.vim       │  ← vim 原生可 source 的语法文件
     │ ./vimfiles/syntax/│
     └─────────────────┘
```

### 在整体架构中的角色

iter15 是**插件生成与验证层**，验证了两个关键闭环：
1. **生成闭环**：VimPluginDef → `vim_generate_vim_file()` → .vim 文件 → 真实 vim 可 source
2. **回载闭环**：.vim 文件 → `vim_load_plugin_file()` → PluginManager → `plugin_highlight_line()` → 正确高亮

同时验证了插件与主程序的物理分离——不同 PluginManager 实例加载不同插件互不干扰。此迭代是 iter16 全量集成前最后的功能验证。