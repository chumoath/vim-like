# iter12: 全量集成 — 编辑器 + 插件管理器 + C语法高亮

## 构建产物

| 文件 | 大小 | 说明 |
|------|------|------|
| `vim` | 83K | 带语法高亮的完整编辑器 |
| `test_editor` | 96K | 全量测试(31用例) |

## 新增功能

### 插件管理器 (PluginManager)

| 命令 | vim等价 | 说明 |
|------|---------|------|
| 自动检测 | `autocmd BufReadPost` | 打开.c/.h文件自动设置filetype=c |
| `:set filetype=c` | `:set filetype=c` | 手动设置文件类型 |
| `:set syntax=c` | `:set syntax=c` | 手动设置语法高亮方案 |

### C 语法高亮

| HlKind | 颜色 | vim等价 | 匹配内容 |
|--------|------|---------|----------|
| HL_KEYWORD | 红 | cStatement | if/while/for/return/... |
| HL_TYPE | 绿 | cType | int/char/void/struct/... |
| HL_STRING | 黄 | cString | "..." / '...' |
| HL_COMMENT | 蓝 | cComment | // / /* */ |
| HL_NUMBER | 品红 | cNumber | 42/0xFF |
| HL_PREPROC | 青 | cPreProc | #include/#define |
| HL_FUNC | 红 | cFunction | 标识符( |

## 文件清单

```
iter12/
├── editor.h              # 类型定义(Plugin类型在Editor之前)
├── editor_core.c         # 核心逻辑 + 插件集成
├── plugin_manager.c      # 插件管理器实现
├── c_syntax_plugin.c     # C语法高亮插件
├── vim.c                 # ncurses UI + 彩色高亮渲染
├── test_editor.c         # 全量测试
├── Makefile
└── README.md
```

## 测试结果

31/31 passed, 0 failed

### 模块依赖图

```
┌─────────────────────────────────────────┐
│  vim.c (UI)                             │
│  - ncurses + 彩色高亮渲染(hl_kind_color) │
└──────────────────┬──────────────────────┘
                   │ 调用 plugin_highlight_line()
                   ▼
┌─────────────────────────────────────────┐
│  editor_core.c (Logic)                  │
│  - 编辑器核心 + PluginManager 集成      │
└──────┬──────────────────┬───────────────┘
       │                  │
       ▼                  ▼
┌──────────────┐  ┌───────────────────┐
│plugin_manager│  │ c_syntax_plugin.c │
│    .c        │◄─┤ (通过 register    │
│(插件调度)    │  │  注册到管理器)     │
└──────────────┘  └───────────────────┘
```

### 在整体架构中的角色

iter12 是**首次全量集成**：将编辑器核心（editor_core.c）、插件管理器（plugin_manager.c）和 C 语法高亮插件（c_syntax_plugin.c）合并为一个可运行的编辑器。vim.c 通过 `hl_kind_color()` 将 HlKind 映射为 ncurses 颜色对，实现了从"插件输出 HlSegment → UI 渲染彩色"的完整链路。此迭代验证了模块间接口的正确衔接，是后续 vim 插件加载器集成的基础。
