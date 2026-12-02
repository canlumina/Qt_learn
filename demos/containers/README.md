# 容器控件练习

本目录存放自己根据 `examples/containers/` 编写的容器控件 demo，每个页面各占一对 `.h/.cpp`，统一由 `learn` 主窗口加载。

已有练习：

- `widget.h / .cpp`：QWidget，使用复选框整体启用或禁用包含名称、0～100 目标值的参数区域，禁用期间保留输入内容。见 [开发记录](../../docs/logs/2026-11-28-21-QWidget参数区域启用与禁用.md)。
- `groupbox.h / .cpp`：QGroupBox，采样方式和高级配置各含一组独立互斥的单选按钮；取消高级配置标题旁的勾选会禁用该组，重新勾选后保留原有选项。见 [开发记录](../../docs/logs/2026-11-29-22-QGroupBox单选分组与整体禁用.md)。
- `tabwidget.h / .cpp`：QTabWidget，将设备名称和采样次数放入“连接”“采样”两个选项卡，切换时回显当前页名称并保留输入。见 [开发记录](../../docs/logs/2026-11-29-23-QTabWidget选项卡与页面切换.md)。
- `stackwidget.h / .cpp`：QStackedWidget，左侧列表切换右侧“概览”“参数”页面，默认选中概览，来回切换时保留参数页中的名称输入。见 [开发记录](../../docs/logs/2026-11-29-24-QStackedWidget导航与页面切换.md)。
- `dockwidget.h / .cpp`：QDockWidget，在页面中嵌入 QMainWindow，提供只读日志面板，支持停靠、浮动，以及关闭后用按钮恢复显示。见 [开发记录](../../docs/logs/2026-11-29-25-QDockWidget停靠与显示切换.md)。
- `mdiarea.h / .cpp`：QMdiArea，默认打开一份临时文档，可继续新建独立的编辑子窗口，支持平铺与层叠，关闭子窗口时释放文档且不保存内容。见 [开发记录](../../docs/logs/2026-12-01-27-QMdiArea多文档与窗口排列.md)。

新增练习时：

1. 创建继承 QWidget 的页面，为构造函数和其他函数补充中文注释。
2. 在根目录 `CMakeLists.txt` 的容器控件区域列出 `.h/.cpp`。
3. 在 `mainwindow.cpp` 中包含头文件并调用 `addDemo()` 注册页面。
4. 维护开发记录、根目录 README 和 `docs/Qt基本控件速查.md`，已有 ✅ 不重复标记。

QWidget、QGroupBox、QTabWidget、QStackedWidget、QDockWidget、QMdiArea 已完成独立练习；QFrame 的边框容器练习位于 `demos/display/`。下一项建议实现 QScrollArea，练习内容超出窗口时滚动及内容随窗口调整大小，再学习 QSplitter 的可拖动分栏。QDockWidget 后续可练习保存和恢复主窗口的停靠布局，QMdiArea 可继续练习活动子窗口切换和关闭前的保存提示。参考教程见 [容器示例与完整代码](../../docs/basic/containers.md)。
