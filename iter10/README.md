# iter10: C 语言高亮插件 — 测试先行

## 测试的接口

### `c_plugin_match(const char *filename, const char *first_line)`

| 项目 | 说明 |
|------|------|
| 入参 | `filename` - 文件名, `first_line` - 首行(shebang检测,暂未使用) |
| 出参 | `int` - 1=匹配C文件, 0=不匹配 |
| 效果 | 按.c/.h扩展名判断是否为C源文件 |
| 模块 | **Plugin / C Syntax** |
| 角色 | 对应vim `autocmd BufReadPost *.c set filetype=c` |

### `c_plugin_syntax_line(const char *line, int line_num, HlLine *hl)`

| 项目 | 说明 |
|------|------|
| 入参 | `line` - 行内容, `line_num` - 行号, `hl` - 输出高亮段 |
| 出参 | void(通过hl返回) |
| 效果 | 分析一行C代码，识别关键字/类型/字符串/注释/数字/预处理/函数调用，填充HlSegment数组 |
| 模块 | **Plugin / C Syntax** |
| 角色 | 对应vim `syntax match`/`syntax keyword`规则的执行等价物 |

### `c_plugin_register(PluginManager *pm)`

| 项目 | 说明 |
|------|------|
| 入参 | `pm` - 插件管理器 |
| 出参 | `int` - 插件索引 |
| 效果 | 将C语法插件注册到管理器，等价于vim加载`~/.vim/plugin/c_syntax.vim` |
| 模块 | **Plugin / C Syntax** |
| 角色 | 插件自注册入口，模拟vim的`runtime plugin/c_syntax.vim` |

## 高亮规则映射 (vim 兼容)

| HlKind | vim syntax group | 匹配内容 |
|--------|-----------------|----------|
| HL_KEYWORD | cStatement | if/while/for/return/break/continue/... |
| HL_TYPE | cType | int/char/void/struct/const/static/... |
| HL_STRING | cString | "..." 和 '...' |
| HL_COMMENT | cComment | // 和 /* */ |
| HL_NUMBER | cNumber | 42/0xFF/3.14 |
| HL_PREPROC | cPreProc | #include/#define/#ifdef/... |
| HL_FUNC | cFunction | 标识符后跟( |

## 测试用例清单 (25个)

| 用例 | 验证点 |
|------|--------|
| `c_match_dot_c` | .c文件匹配 |
| `c_match_dot_h` | .h文件匹配 |
| `c_match_no_match` | .py/.txt/Makefile不匹配 |
| `c_register` | 注册到管理器 |
| `c_hl_keyword_int` | int识别为类型 |
| `c_hl_keyword_return` | return识别为关键字 |
| `c_hl_keyword_if` | if识别为关键字 |
| `c_hl_keyword_while` | while识别为关键字 |
| `c_hl_keyword_for` | for识别为关键字 |
| `c_hl_type_void` | void识别为类型 |
| `c_hl_type_struct` | struct识别为类型 |
| `c_hl_string_double` | 双引号字符串 |
| `c_hl_string_single` | 单引号字符 |
| `c_hl_comment_line` | //行注释 |
| `c_hl_comment_block_start` | /*块注释*/ |
| `c_hl_number` | 数字字面量 |
| `c_hl_preproc_include` | #include预处理 |
| `c_hl_preproc_define` | #define预处理 |
| `c_hl_func_call` | 函数调用 |
| `c_hl_func_def` | 函数定义 |
| `c_hl_empty_line` | 空行无高亮 |
| `c_hl_plain_text` | 普通赋值无关键字高亮 |
| `c_hl_multiple_keywords` | 一行多个关键字 |
| `c_hl_keyword_in_middle` | 行中位置的int |
| `c_integrate_detect_and_hl` | 检测+高亮集成 |

### 模块依赖图

```
┌─────────────────────┐
│  plugin_manager.c   │
│  (Plugin Manager)   │
└──────────┬──────────┘
           │ plugin_register()
           ▼
┌─────────────────────┐
│  c_syntax_plugin.c  │  ← 依赖 Plugin Manager 的注册接口
│  (C Syntax Plugin)  │
└──────────┬──────────┘
           │
           │ 被以下模块依赖:
           ├── editor_core.c      (内置调用 c_plugin_register)
           └── vim_plugin_loader.c (通过 match 回调间接调用 c_plugin_match)
```

### 在整体架构中的角色

C Syntax Plugin 是**首个具体语言插件**，验证了 Plugin Manager 的可扩展性。它提供 `.c`/`.h` 文件匹配和 C 语言语法高亮，是编辑器内置的默认插件。同时它也是 vim_plugin_loader 的参考实现——.vim 插件生成的语法规则需与 c_plugin_syntax_line 的 HlKind 输出保持一致。
