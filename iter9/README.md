# iter9: 插件管理器核心实现

## 实现的接口

所有 iter8 定义的接口在本迭代完整实现，详见 iter8/README.md。

## 实现文件

| 文件 | 说明 |
|------|------|
| `plugin_manager.c` | 插件管理器全部实现，约120行 |

## 关键实现细节

| 函数 | 实现策略 |
|------|----------|
| `plugin_register` | 数组追加，满时返回-1 |
| `plugin_detect_filetype` | 遍历所有enabled插件，调用match回调，首个匹配即返回 |
| `plugin_set_filetype` | 设置ft字符串 + 线性搜索匹配插件设置active_plugin |
| `plugin_highlight_line` | 检查active_plugin有效性和enabled标志，调用syntax_line回调 |
| `plugin_enable/disable` | 通过plugin_find定位后修改enabled标志 |

## 测试结果

16/16 passed, 0 failed (复用iter8全部测试用例)
