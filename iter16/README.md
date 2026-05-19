# iter16: 全量集成 — 插件分离 + 自动加载 + vim 兼容

## 架构

```
┌─────────────────────────────────────────────┐
│  vim.c (UI)                                 │
│  - ncurses + 彩色高亮渲染                    │
│  - 启动时自动加载 ~/.vim/plugin/*.vim        │
│  - 打开文件时按 filetype 加载 syntax/*.vim   │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────▼──────────────────────────┐
│  editor_core.c (Logic)                      │
│  - 编辑器核心 + PluginManager 集成          │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────▼──────────────────────────┐
│  plugin_manager.c                           │
│  - 插件注册/检测/高亮调度                    │
│  - data指针: NULL=C回调, 非空=VimPluginDef  │
└──────┬───────────────┬──────────────────────┘
       │               │
┌──────▼──────┐  ┌─────▼──────────────────────┐
│ c_syntax_   │  │ vim_plugin_loader.c        │
│ plugin.c    │  │ - 解析 .vim 文件            │
│ (内置C插件) │  │ - 生成 .vim 文件            │
│             │  │ - 自动加载目录扫描           │
└─────────────┘  │ - vim兼容语法解析           │
                 └────┬────────────────────────┘
                      │
           ┌──────────▼──────────┐
           │ ~/.vim/plugin/*.vim │  ← vim原生可用的插件文件
           │ ~/.vim/syntax/*.vim │
           └─────────────────────┘
```

## 插件与主程序分离

| 特性 | 实现 |
|------|------|
| 物理分离 | 插件是独立 .vim 文件，不编译进主程序 |
| 自动加载 | 启动扫描 `~/.vim/plugin/` 和 `./vimfiles/plugin/` |
| 按需加载 | 打开文件时按 filetype 加载 `syntax/{ft}.vim` |
| vim兼容 | 生成的 .vim 文件含标准vim语法：`if exists("b:current_syntax")` / `let b:current_syntax = "c"` |
| 双向兼容 | .vim 文件既被本编辑器加载，也被真实vim加载 |

## vim 兼容性验证

```vim
" /tmp/c.vim — 由编辑器自动生成，vim可直接source
" Vim syntax file
" Language: c

if exists("b:current_syntax")
  finish
endif

syntax keyword cStatement if else while for return
syntax keyword cType int void char
hi cStatement ctermfg=red
hi cType ctermfg=green

let b:current_syntax = "c"
```

验证: `vim -u NONE -c "source /tmp/c.vim" -c "echo b:current_syntax" -c "qa!"` → 输出 `c`

## 测试结果

24/24 passed, 0 failed
