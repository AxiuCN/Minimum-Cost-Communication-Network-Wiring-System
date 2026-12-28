# 测试说明

本目录是课程设计的开发验证工程，不属于程序源码，也不计入提交的源码行数。

## 一键运行

环境：Windows、MSVC 的 `cl`（PATH 中可用）、Python 3.8 及以上。源码为 UTF-8 无 BOM，编译时由脚本传入 `/source-charset:utf-8 /execution-charset:gbk`。

在仓库根目录或任意目录执行：

```bat
python tests/run_tests.py
```

脚本会先清空并重建 `tests/_work/`，在其中编译程序、执行全部测试，日志写入 `tests/_work/logs/`。`tests/_work/` 已被 `.gitignore` 忽略。全部通过时退出码为 0。

已在 Windows 10、Visual Studio 2026 自带的 MSVC 19.52、Python 3.12 上实测通过。

## 测试组成

| 文件 | 测试内容 | 检查数 |
|---|---|---:|
| `test_core.c` | Prim/Kruskal 最小生成森林、内置样例全部起点、多分量图、无边图、边方向、300 组随机图与数据结构不变量 | 1562 |
| `test_review.c`（`misc`） | 城市名称空白字符、城市/线路数量边界、删除城市后的矩阵与边集一致性、Dijkstra 正常/同城/不可达/等价最短路、`ReadLine` 长度边界 | 62 |
| `test_review.c`（`password`） | 密码初始化、损坏/不可读/格式错误时拒绝认证、含 `Z` 密码、保存失败 | 25 |
| `test_review.c`（`files`） | 严格格式、超长行、缺失/无法打开/格式错误分类、回滚、保存和结果文件失败保护 | 57 |
| `test_review_menu.py` | 启动真实 `netdesign.exe`，用标准输入驱动菜单，检查权限、损坏文件启动、保存/恢复、`ERR_OPEN`/`ERR_WRITE` 提示 | 52 |

合计 **1758 项检查**（核心回归 1562 + 审核与复审整改 196）。最近一次运行结果全部通过，编译 0 警告、0 错误。

## 分层原因

- `test_core.c`、`test_review.c` 是 C 测试驱动，直接链接 `graph.c`、`mst.c`、`path.c`、`file.c`、`menu.c`，可以检查函数返回值、`Graph` 状态、`g_changed`、文件内容等内部状态。
- `test_review_menu.py` 用 Python 的 `subprocess` 启动真实 `netdesign.exe`，验证菜单交互、权限与启动流程。
- `run_tests.py` 统一负责调用 `cl`、运行两类测试、核对检查数量并返回退出码。

单独运行菜单测试的方式：

```bat
python tests/test_review_menu.py --exe tests/_work/build/netdesign.exe --work-dir tests/_work/run_menu
```

需要先由 `run_tests.py` 编译出 `netdesign.exe`。C 测试驱动由 `run_tests.py` 自动编译，不需要手工运行。
