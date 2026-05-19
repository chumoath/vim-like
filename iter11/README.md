# iter11: C 语言高亮插件实现

## 实现文件

| 文件 | 说明 |
|------|------|
| `c_syntax_plugin.c` | C语法高亮插件完整实现，约200行 |

## 关键实现策略

| 功能 | 策略 |
|------|------|
| 文件匹配 | 扩展名.c/.h后缀比较 |
| 关键字/类型识别 | 两个静态词表`c_keywords[]`和`c_types[]`，逐位置match_word检查 |
| 字符串 | 从引号开始扫描到配对引号，处理转义`\"`/`\'` |
| 行注释 | `//`开始到行尾 |
| 块注释 | `/*`到`*/`（单行内） |
| 数字 | isdigit开头，支持0x十六进制 |
| 预处理 | `#`开头整行 |
| 函数 | 标识符后跟`(` |
| 优先级 | 注释/字符串/预处理 > 类型 > 关键字 > 函数 > 普通标识符 |
| 去重 | `is_in_seg()`防止重叠高亮 |

## 测试结果

25/25 passed, 0 failed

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

iter11 是 iter10 定义的 C Syntax Plugin 的**完整实现**。它通过静态词表 + 优先级扫描实现关键字/类型/字符串/注释/数字/预处理/函数调用的识别，是编辑器内置的 C 语言高亮引擎。其 HlKind 输出定义了整个系统的语法高亮语义，vim_plugin_loader 生成的 .vim 文件必须与这些 HlKind 映射一致。
