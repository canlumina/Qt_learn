# QDockWidget：日志面板停靠与显示切换

日期：2026-11-29

## 本次练习

在 `demos/containers/dockwidget.h / .cpp` 实现 `DockWidget` 页面，通过 `learn` 主窗口的 `QDockWidget` 项打开。外层 QVBoxLayout 排列说明文字、显示切换按钮和一个嵌入的 QMainWindow，内层主窗口提供中央区域和停靠区域。

QDockWidget 常用于 IDE、调试工具中的日志、属性和资源列表面板。常用方式是通过 `setWidget()` 放入面板内容，再用 QMainWindow 的 `addDockWidget()` 放到指定停靠区域。面板可以移动、浮动或关闭，并可将 `toggleViewAction()` 放到菜单或工具按钮中控制显示。

本例中央区域用 QLabel 显示“中央编辑区域”作为占位，并不是可输入的编辑器。“日志面板”初始停靠在底部，允许停靠在左侧、右侧和底部；内容为只读 QPlainTextEdit，显示拖动提示。上方按钮复用日志面板的显示切换动作，关闭面板后可点击按钮恢复。页面只演示界面布局，不读取实际日志、不操作设备，也不保存停靠布局。

## 关键代码

```cpp
auto *window = new QMainWindow(this);
/* 作为页面内的普通子控件使用，同时保留主窗口的停靠区域。 */
window->setWindowFlags(Qt::Widget);
window->setCentralWidget(new QLabel(tr("中央编辑区域"), window));

auto *dock = new QDockWidget(tr("日志面板"), window);
dock->setAllowedAreas(Qt::LeftDockWidgetArea
                      | Qt::RightDockWidgetArea
                      | Qt::BottomDockWidgetArea);
auto *log = new QPlainTextEdit(dock);
log->setReadOnly(true);
log->setPlainText(tr("拖动标题栏可改变停靠位置。"));
dock->setWidget(log);
window->addDockWidget(Qt::BottomDockWidgetArea, dock);

auto *show = new QToolButton(this);
/* 面板关闭后，通过同一动作恢复显示，不需要重新创建面板。 */
show->setDefaultAction(dock->toggleViewAction());
```

以上为代码节选，完整构造函数和外层布局见 `demos/containers/dockwidget.cpp`。

- QMainWindow 自带中央区域与停靠区域，QDockWidget 通过主窗口管理停靠。本例在普通 QWidget 页面中嵌入内层主窗口，并将它加入外层布局。
- `setAllowedAreas()` 限制允许停靠的位置，`addDockWidget()` 指定初始停靠位置；本例不允许停靠到顶部。浮动是面板离开停靠区域的状态，需在桌面环境中验证实际交互效果。
- `setWidget()` 设置面板内部内容，`setReadOnly(true)` 防止用户编辑提示文字；这里没有接入日志采集或追加逻辑。
- `toggleViewAction()` 提供与面板可见状态关联的动作，QToolButton 通过 `setDefaultAction()` 使用该动作，支持显示与隐藏。默认关闭行为隐藏面板，不销毁本例的面板或文本内容。
- 子控件由 Qt 父子对象机制管理，无需额外析构函数释放；所有界面操作须在 QApplication 创建后的 GUI 线程执行。

## 文件和学习进度

- 新增 `demos/containers/dockwidget.h / .cpp`，保留停靠面板示例结构，补充嵌入主窗口、允许停靠区域和显示切换动作的中文注释。
- 根 `CMakeLists.txt` 将源码加入 `learn`；`mainwindow.cpp` 包含头文件并注册页面。
- 更新容器分类 README、根 README 文档索引，以及控件速查中的控件说明和分类汇总。
- 保留已有 `✅ QDockWidget`，注明已完成个人练习，从后续待学扩展项中移除；容器基础练习仍建议继续 QScrollArea → QSplitter，停靠面板后续可扩展保存和恢复布局。

## 验证

沿用现有 Qt 5.15.2、系统 C++ 编译器和 Ninja 配置，提交前检查 `learn` 目标：

```bash
cmake --build build/qt5 --target learn --parallel 4
```

上述命令执行成功，`learn` 目标编译、链接通过；差异空白检查通过，4 份更新文档中的 39 个本地链接均有效，敏感字段及敏感配置文件名检查未发现匹配。

尚未手动验证真实桌面的拖动停靠、浮动、关闭恢复和窗口缩放，也未验证 Qt 6 或开发板。建议运行后将日志面板在左侧、右侧和底部之间移动，尝试浮动；关闭面板后点击上方按钮，确认面板恢复显示且内容仍在。
