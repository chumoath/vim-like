# Vim-like Editor — 项目总览

## 目录结构

```
/root/opencode/
├── iter1/          # Buffer操作         (11 tests)
├── iter2/          # 光标移动           (22 tests)
├── iter3/          # 插入模式           (19 tests)
├── iter4/          # 删除/复制/粘贴     (13 tests)
├── iter5/          # 搜索与命令模式     (11 tests)
├── iter6/          # 撤销               (15 tests)
├── iter7/          # 文件IO             (7 tests)
├── iter8/          # 插件管理器API设计  (16 tests)
├── iter9/          # 插件管理器实现     (16 tests)
├── iter10/         # C高亮插件测试      (25 tests)
├── iter11/         # C高亮插件实现      (25 tests)
├── iter12/         # 集成+插件+高亮     (31 tests)
├── iter13/         # vim兼容加载器API   (15 tests)
├── iter14/         # vim兼容加载器实现  (15 tests)
├── iter15/         # .vim生成+vim验证   (6 tests)
├── iter16/         # 全量集成+自动加载  (24 tests)
└── final/          # 编辑器核心集成+vim UI
```

每个迭代目录包含：
- `editor.h` — 类型定义与接口声明
- `editor_core.c` — 核心逻辑实现(无ncurses依赖)
- `plugin_manager.c` — 插件管理器(iter8+)
- `c_syntax_plugin.c` — C语法高亮插件(iter10+)
- `vim_plugin_loader.c` — vim兼容插件加载器(iter13+)
- `test_editor.c` — 本迭代测试用例
- `Makefile` — 构建与测试
- `README.md` — 接口文档

---

## 架构图

```
┌───────────────────────────────────────────────────────────────┐
│                        vim.c (UI Layer)                       │
│  ┌───────────┐  ┌──────────────┐  ┌─────────────────────┐   │
│  │  initscr  │  │  draw_screen │  │  getch → process    │   │
│  │  raw/noecho│  │ +hl_kind_color│  │  (event loop)       │   │
│  └───────────┘  └──────────────┘  └─────────────────────┘   │
│         │              ▲   ▲                  │                │
│         │              │   │                  ▼                │
└─────────┼──────────────┼───┼──────────────────────────────────┘
          │              │   │
══════════╪══════════════╪═══╪══════════════════════════════════
          │              │   │
┌─────────▼──────────────▼───▼──────────────────────────────────┐
│                  editor_core.c (Logic Layer)                   │
│                                                                │
│  ┌──────────────────────────────────────────────────────────┐ │
│  │                editor_process(e, ch)                      │ │
│  │   ┌─────────────┬─────────────┬────────────────────┐    │ │
│  │   │  Normal     │  Insert     │  Command           │    │ │
│  │   │  Handler    │  Handler    │  Mode Handler      │    │ │
│  │   └──────┬──────┴──────┬──────┴────────┬─────────┘    │ │
│  └──────────┼─────────────┼───────────────┼──────────────┘ │
│             │             │               │                  │
│  ┌──────────▼─────────────▼───────────────▼──────────────┐  │
│  │               Edit Operations                        │  │
│  │ insert_char delete_char yank_line delete_line        │  │
│  │ paste_after paste_before join_line search            │  │
│  └─────────────────────┬───────────────────────────────┘  │
│                          │                                   │
│  ┌───────────────────────▼───────────────────────────────┐  │
│  │               Buffer (FileBuffer)                     │  │
│  │ buf_init buf_free buf_insert_line buf_delete_line    │  │
│  │ buf_ensure_cap buf_line_len                          │  │
│  └───────────────────────────────────────────────────────┘  │
│                                                              │
│  ┌───────────────┐  ┌──────────────┐  ┌─────────────────┐   │
│  │  Undo Stack   │  │  Clipboard   │  │  Cursor         │   │
│  │  undo_push    │  │  clipboard[] │  │  clamp_cursor   │   │
│  │  undo_pop     │  │  is_lines    │  │  adjust_scroll  │   │
│  │  snapshot_    │  │  len         │  │  row / col      │   │
│  │   create/free │  └──────────────┘  └─────────────────┘   │
│  └───────────────┘                                          │
│                                                              │
│  ┌───────────────────────────────────────────────────────┐   │
│  │                File I/O                              │   │
│  │  editor_load  editor_save  editor_save_as            │   │
│  └───────────────────────────────────────────────────────┘   │
│                                                              │
│  ┌───────────────────────────────────────────────────────┐   │
│  │          Plugin Manager (vim-compatible)              │   │
│  │  plugin_register    plugin_detect_filetype            │   │
│  │  plugin_set_filetype  plugin_set_syntax              │   │
│  │  plugin_highlight_line  plugin_enable/disable         │   │
│  │  plugin_find  hl_kind_name                           │   │
│  │  Plugin.data ──► NULL=C回调  非空=VimPluginDef*     │   │
│  └──────────────────────┬────────────────────────────────┘   │
│                          │                                    │
│  ┌──────────────────────▼────────────────────────────────┐   │
│  │              Plugins (vim-compatible)                  │   │
│  │  ┌─────────────────────────────────────────────────┐  │   │
│  │  │  c_syntax_plugin.c (内置C插件)                  │  │   │
│  │  │  c_plugin_match  c_plugin_syntax_line           │  │   │
│  │  │  c_plugin_register                              │  │   │
│  │  └─────────────────────────────────────────────────┘  │   │
│  │  ┌─────────────────────────────────────────────────┐  │   │
│  │  │  vim_plugin_loader.c (.vim文件动态加载)         │  │   │
│  │  │  vim_parse_syntax_keyword/match/region          │  │   │
│  │  │  vim_parse_highlight  vim_load_plugin_file      │  │   │
│  │  │  vim_load_plugin_dir  vim_load_syntax_dir       │  │   │
│  │  │  vim_generate_vim_file  vim_plugin_auto_load    │  │   │
│  │  │  vim_plugin_register_from_def                   │  │   │
│  │  └─────────────────────────────────────────────────┘  │   │
│  └───────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────┘
                          │
                          │ .vim文件 (与主程序物理分离)
                          ▼
           ┌──────────────────────────────────┐
           │  ~/.vim/plugin/*.vim             │
           │  ~/.vim/syntax/c.vim             │
           │  ./vimfiles/plugin/*.vim         │
           │  ./vimfiles/syntax/c.vim         │
           │  (真实vim可直接 :source 加载)   │
           └──────────────────────────────────┘
```

### 模块职责

| 模块 | 职责 | 依赖 | 文件 |
|------|------|------|------|
| **UI Layer** | ncurses初始化、彩色渲染、事件循环 | editor_core | vim.c |
| **Normal Handler** | Normal模式命令分发与执行 | Edit Ops, Undo, Cursor, Plugin | editor_core.c |
| **Insert Handler** | Insert模式字符输入处理 | Edit Ops, Undo | editor_core.c |
| **Command Handler** | 命令模式输入收集与执行 | File I/O, Search, Plugin | editor_core.c |
| **Edit Operations** | 文本编辑原子操作 | Buffer | editor_core.c |
| **Buffer** | 行存储与增删查 | libc | editor_core.c |
| **Undo Stack** | 快照存储与恢复 | Buffer | editor_core.c |
| **Cursor** | 光标钳位与视口滚动 | Buffer | editor_core.c |
| **File I/O** | 文件读写持久化 | Buffer, libc | editor_core.c |
| **Plugin Manager** | 插件注册/检测/高亮调度 | Plugins | plugin_manager.c |
| **C Syntax Plugin** | C语言语法高亮规则(内置) | Plugin Manager | c_syntax_plugin.c |
| **Vim Plugin Loader** | .vim文件解析/生成/自动加载 | Plugin Manager, libc | vim_plugin_loader.c |
| **.vim Plugin Files** | vim原生语法定义(与主程序分离) | vim, Loader | ~/.vim/**/*.vim |

---

## 流程图 — 编辑器主循环

```
          ┌──────────────┐
          │    启动      │
          │  editor_init │
          │  editor_load │
          └──────┬───────┘
                 │
          ┌──────▼───────┐
          │   initscr    │
          │   raw/noecho │
          │ start_color  │
          └──────┬───────┘
                 │
       ┌─────────▼──────────┐
       │   draw_screen      │◄─────────────────────┐
       │   (含语法高亮渲染) │                       │
       └─────────┬──────────┘                       │
                 │                                  │
       ┌─────────▼──────────┐                       │
       │   ch = getch()     │                       │
       └─────────┬──────────┘                       │
                 │                                  │
       ┌─────────▼──────────────┐                   │
       │   editor_process(e, ch)│                   │
       └─────────┬──────────────┘                   │
                 │                                  │
        ┌────────▼────────┐                         │
        │   quit == 1?    │──Yes──► endwin/exit     │
        └────────┬────────┘                         │
                 │ No                               │
                 └──────────────────────────────────┘
```

---

## 流程图 — editor_process 内部分发

```
       editor_process(e, ch)
               │
        ┌──────▼──────┐
        │  mode == ?  │
        └──┬─────┬────┘
           │     │     │
     ┌─────▼┐ ┌──▼──┐ ┌▼──────┐
     │NORMAL│ │INSERT│ │COMMAND│
     └──┬───┘ └──┬───┘ └──┬────┘
        │        │        │
        ▼        ▼        ▼
  handle_normal  handle_   handle_
  (ch)          insert    command_
                (ch)      mode(ch)
        │        │        │
        └────┬───┘────────┘
             │
        ┌────▼─────┐
        │clamp_cursor│
        │adjust_scroll│
        └───────────┘
```

---

## 流程图 — 插件自动加载

```
  editor_init
       │
       ▼
  plugin_mgr_init
       │
       ├──► c_plugin_register  (内置C插件)
       │
       ▼
  vim_plugin_auto_load
       │
       ├──► 扫描 ~/.vim/plugin/*.vim
       │       │
       │       ├── 找到 .vim 文件
       │       │     │
       │       │     ▼
       │       │   vim_load_plugin_file
       │       │     │
       │       │     ├── 解析 syntax keyword/match/region
       │       │     ├── 解析 hi ... ctermfg=...
       │       │     └── vim_plugin_register_from_def
       │       │           │
       │       │           └── plugin_register(data=VimPluginDef*)
       │       │
       │       └── 下一个文件...
       │
       ├──► 扫描 ./vimfiles/plugin/*.vim
       │
       └──► 扫描 ./vimfiles/syntax/*.vim
               │
               └── 同上流程
```

---

## 流程图 — 文件打开时 filetype 检测 + 高亮

```
  editor_load(filename)
       │
       ├──► 读取文件内容到Buffer
       │
       ▼
  plugin_detect_filetype(filename, first_line)
       │
       ├──► 遍历已注册插件
       │       │
       │       ├── plugin[i].match(filename, first_line)
       │       │     │
       │       │     ├── 匹配 ──► filetype=plugin[i].filetype
       │       │     │           active_plugin=i
       │       │     │
       │       │     └── 不匹配 ──► 继续
       │       │
       │       └── 无匹配 ──► filetype=""
       │
       └──► filetype已知
               │
               ▼
         按需加载 syntax/{filetype}.vim
               │
               ▼
         draw_screen 逐行调用
               │
               ▼
         plugin_highlight_line(line, linenum, &hl)
               │
               ├──► data != NULL?
               │       │
               │       ├── Yes ──► 应用VimPluginDef规则
               │       │           (keyword匹配/match正则/region匹配)
               │       │
               │       └── No  ──► 调用C回调 syntax_line()
               │
               └──► 返回 HlLine { segs[], count }
                       │
                       ▼
                   UI按HlKind着色渲染
```

---

## 时序图 — 编辑操作 "ihello\<ESC\>:wq\<CR\>"

```
 User          UI(vim.c)       editor_process    handle_normal    handle_insert    handle_command    Undo    Buffer    FileIO
  │               │                 │                 │                 │                 │           │       │        │
  │──'i'─────────►│────────────────►│────────────────►│                 │                 │           │       │        │
  │               │                 │                 │──undo_push()──►│                 │──────────►│       │        │
  │               │                 │                 │──mode=INSERT──►│                 │           │       │        │
  │               │                 │                 │                 │                 │           │       │        │
  │──'h'─────────►│────────────────►│────────────────►│───────────────►│                 │           │       │        │
  │               │                 │                 │                 │──undo_push()──►│──────────►│       │        │
  │               │                 │                 │                 │──insert_char──►│──────────►│──────►│        │
  │──'e'─────────►│────────────────►│────────────────►│───────────────►│──insert_char──►│──────────►│──────►│        │
  │──'l'─────────►│──(同上)────────►│                 │                 │                 │           │       │        │
  │──'l'─────────►│                 │                 │                 │                 │           │       │        │
  │──'o'─────────►│                 │                 │                 │                 │           │       │        │
  │               │                 │                 │                 │                 │           │       │        │
  │──ESC─────────►│────────────────►│────────────────►│───────────────►│──mode=NORMAL──►│           │       │        │
  │               │                 │                 │                 │──col--          │           │       │        │
  │               │                 │                 │                 │                 │           │       │        │
  │──':'─────────►│────────────────►│────────────────►│──mode=COMMAND─►│                 │           │       │        │
  │               │                 │                 │                 │                 │           │       │        │
  │──'w'─────────►│────────────────►│────────────────►│───────────────►│───────────────►│──cmd_buf  │       │        │
  │──'q'─────────►│────────────────►│────────────────►│───────────────►│───────────────►│──cmd_buf  │       │        │
  │               │                 │                 │                 │                 │           │       │        │
  │──CR──────────►│────────────────►│────────────────►│───────────────►│───────────────►│──execute──│       │        │
  │               │                 │                 │                 │──────────►│──────►│──────►│        │
  │               │                 │                 │                 │  editor_save│  write │  fopen │        │
  │               │                 │                 │                 │──quit=1───►│       │  fwrite│        │
  │               │                 │                 │                 │           │       │  fclose │        │
  │               │                 │                 │                 │           │       │        │        │
  │               │──endwin/exit────│                 │                 │           │       │        │        │
```

---

## 时序图 — 撤销操作 "ddu"

```
 User          editor_process    handle_normal    undo_push/pop    Buffer
  │               │                 │                 │              │
  │──'d'─────────►│────────────────►│                 │              │
  │               │                 │──pending_d=1──►│              │
  │               │                 │                 │              │
  │──'d'─────────►│────────────────►│                 │              │
  │               │                 │──undo_push()──►│              │
  │               │                 │                 │──snapshot───►│ (保存当前3行)
  │               │                 │──delete_line──►│─────────────►│ (删除中间行)
  │               │                 │                 │              │
  │──'u'─────────►│────────────────►│                 │              │
  │               │                 │──undo_pop()───►│              │
  │               │                 │                 │──restore────►│ (恢复3行)
  │               │                 │                 │              │
```

---

## 时序图 — 插件自动加载 + .vim文件高亮

```
 editor_init      PluginMgr    vim_plugin_     c_syntax_     ~/.vim/
     │               │         loader          plugin        syntax/c.vim
     │               │           │               │               │
     │──mgr_init───►│           │               │               │
     │               │           │               │               │
     │──c_plugin_───│──────────►│──register───►│               │
     │  register    │           │               │               │
     │               │           │               │               │
     │──auto_load──►│──────────►│               │               │
     │               │           │               │               │
     │               │           │──scan dir───►│──────────────►│
     │               │           │               │               │
     │               │           │◄──found c.vim────────────────│
     │               │           │               │               │
     │               │           │──load_file──►│──────────────►│
     │               │           │  (fopen/read)│               │
     │               │           │               │               │
     │               │           │──parse───────│               │
     │               │           │  "syntax     │               │
     │               │           │   keyword    │               │
     │               │           │   cStatement │               │
     │               │           │   if else.." │               │
     │               │           │               │               │
     │               │           │──register_   │               │
     │               │◄──plugin──│  from_def    │               │
     │               │  register │  (data=def*) │               │
     │               │           │               │               │
     │               │           │               │               │
     │               │           │               │               │
     │  (打开test.c)│           │               │               │
     │──detect_ft──►│           │               │               │
     │               │──match──►│──match(".c")─►│               │
     │               │           │──match=1────►│               │
     │               │           │               │               │
     │◄──ft="c"─────│           │               │               │
     │               │           │               │               │
     │  (渲染行)    │           │               │               │
     │──highlight──►│           │               │               │
     │               │──data?──►│               │               │
     │               │  (非空)  │               │               │
     │               │──apply──►│──keyword匹配─│               │
     │               │  rules   │  "int"→HL_TYPE│               │
     │◄──HlLine─────│           │               │               │
     │  {segs:      │           │               │               │
     │   [0,3,TYPE]}│           │               │               │
     │               │           │               │               │
```

---

## 时序图 — .vim 文件双向兼容

```
  本编辑器                    vim_plugin_loader        /tmp/c.vim             vim
     │                            │                       │                    │
     │──generate_vim_file───────►│                       │                    │
     │                            │──fopen("w")──────────►│                    │
     │                            │──fprintf              │                    │
     │                            │  "syntax keyword..."  │                    │
     │                            │  "hi cStmt ctermfg.." │                    │
     │                            │  "let b:current_..."  │                    │
     │                            │──fclose──────────────►│                    │
     │                            │                       │                    │
     │──load_back───────────────►│                       │                    │
     │                            │──fopen("r")──────────►│                    │
     │                            │──parse syntax/hi      │                    │
     │                            │──register_from_def    │                    │
     │◄──插件已注册──────────────│                       │                    │
     │                            │                       │                    │
     │                            │                       │──:source c.vim────►│
     │                            │                       │◄──解析syntax/hi────│
     │                            │                       │                    │
     │                            │                       │                    │──b:current_
     │                            │                       │                    │  syntax="c"
     │                            │                       │                    │
     │  [本编辑器高亮正常]       │                       │  [vim高亮正常]     │
     │                            │                       │                    │
```

---

## 测试统计

| 迭代 | 测试域 | 用例数 | 状态 |
|------|--------|--------|------|
| iter1 | Buffer操作 | 11 | ALL PASS |
| iter2 | 光标移动 | 22 | ALL PASS |
| iter3 | 插入模式 | 19 | ALL PASS |
| iter4 | 删除/复制/粘贴 | 13 | ALL PASS |
| iter5 | 搜索与命令模式 | 11 | ALL PASS |
| iter6 | 撤销 | 15 | ALL PASS |
| iter7 | 文件IO | 7 | ALL PASS |
| iter8 | 插件管理器API | 16 | ALL PASS |
| iter9 | 插件管理器实现 | 16 | ALL PASS |
| iter10 | C高亮插件测试 | 25 | ALL PASS |
| iter11 | C高亮插件实现 | 25 | ALL PASS |
| iter12 | 集成+插件+高亮 | 31 | ALL PASS |
| iter13 | vim兼容加载器API | 15 | ALL PASS |
| iter14 | vim兼容加载器实现 | 15 | ALL PASS |
| iter15 | .vim生成+vim验证 | 6 | ALL PASS |
| iter16 | 全量集成+自动加载 | 24 | ALL PASS |
| **合计** | | **271** | **ALL PASS** |
