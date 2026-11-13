# 简单文本编辑器（实验 2 · Qt 应用程序开发）

基于 Qt 5 + QWidget 的多窗口文本编辑器，界面用 Qt Designer（`mainwindow.ui`）设计，菜单与工具栏通过
QAction 统一驱动，编辑区为 `QPlainTextEdit` 派生类 `CodeEditor`（带行号与当前行高亮）。

## 功能清单

| 分组 | 功能 |
| --- | --- |
| 文件 | 新建、打开、保存、另存为、退出、定时自动保存（选做） |
| 编辑 | 撤销、重做、剪切、复制、粘贴、全选、查找、替换 |
| 格式 | 字体、字体颜色、字体背景色、编辑器背景色、自动换行、显示行号（选做） |
| 查看 | 显示/隐藏工具栏、显示/隐藏状态栏 |
| 帮助 | 关于 |

其他细节：

- 窗口标题随文件修改状态自动加 `*` 前缀，例如 `*demo.txt - 编辑器`；
- 关闭或新建/打开前，未保存的修改会弹出“保存 / 不保存 / 取消”提示；
- 剪切、复制、粘贴、撤销、重做的使能状态与当前编辑状态实时同步；
- 查找支持区分大小写、向上/向下、循环查找，找不到时提示并恢复原光标；
- 全部替换合并为一次撤销操作，并有 10000 次上限防止异常死循环；
- 状态栏实时显示字符数、行数、光标行列与编码。

## 目录结构

```
QtTextEditor/
├── TextEditor.pro          # 主工程
├── main.cpp
├── mainwindow.ui           # Designer 界面：菜单、工具栏、状态栏
├── mainwindow.h/.cpp       # 主窗口逻辑
├── codeeditor.h/.cpp       # 带行号的编辑器控件（提升自 QPlainTextEdit）
├── finddialog.h/.cpp       # 查找对话框
├── replacedialog.h/.cpp    # 替换对话框
├── test/                   # QtTest 自动化测试（18 个用例）
├── shots_tool/             # 生成实验报告截图的辅助程序
└── shots/                  # 截图输出
```

## 编译运行

Qt 5.12.11（实验要求版本）或 Qt 5.15 均可，Windows / macOS / Linux 通用。

```bash
# Qt Creator：打开 TextEditor.pro，选择 Desktop 套件，构建并运行
# 或命令行：
qmake TextEditor.pro
make            # Windows 下为 mingw32-make / nmake
./TextEditor    # 也可带文件路径启动：TextEditor demo.txt
```

## 自动化测试

```bash
cd test
qmake tst_texteditor.pro
make
./tst_texteditor          # Linux 无桌面环境时：QT_QPA_PLATFORM=offscreen ./tst_texteditor
```

测试覆盖：初始界面状态、打开/修改/保存、打开不存在文件、保存到只读目录、撤销重做、
剪切复制粘贴、查找未找到、循环查找、区分大小写、全部替换与单次撤销、空查找串、
替换文本包含查找文本、自动换行与行号开关、背景色、状态栏、自动保存。

## 生成报告截图

```bash
cd shots_tool
qmake shots.pro && make
QT_QPA_PLATFORM=offscreen ./shots ../shots
```
