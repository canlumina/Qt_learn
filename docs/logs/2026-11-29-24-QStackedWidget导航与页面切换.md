# QStackedWidget：导航列表切换概览与参数页

日期：2026-11-29

## 本次练习

在 `demos/containers/stackwidget.h / .cpp` 实现 `StackWidget` 页面，通过 `learn` 主窗口的 `QStackedWidget` 项打开。页面使用 QVBoxLayout 放置说明文字和下方的 QHBoxLayout，横向布局中左侧是导航列表，右侧是堆叠页面。

QStackedWidget 用来在同一区域放置多个页面，一次只显示一个，适合设置中心、侧边导航和向导流程。常用方式是用 `addWidget()` 依次添加页面，再将列表的 `currentRowChanged(int)` 连接到 `setCurrentIndex(int)`。本例列表和页面顺序一致，行号就能直接作为页面索引。

导航包含“概览”和“参数”，宽度最多 140 像素，右侧页面分配额外横向空间。初始选中概览，显示“设备处于演示模式”；切换到参数页后可以输入名称，再切回概览并返回参数页，名称仍保留。本例只演示页面导航，不保存参数、不连接设备。

## 关键代码

```cpp
auto *navigation = new QListWidget(this);
navigation->addItems({tr("概览"), tr("参数")});
navigation->setMaximumWidth(140);

auto *stack = new QStackedWidget(this);
/* 导航顺序和页面添加顺序必须一致。 */
stack->addWidget(new QLabel(tr("概览页面：设备处于演示模式"), stack));
auto *parameters = new QWidget(stack);
auto *form = new QFormLayout(parameters);
form->addRow(tr("名称："), new QLineEdit(parameters));
stack->addWidget(parameters);

connect(navigation, &QListWidget::currentRowChanged,
        stack, &QStackedWidget::setCurrentIndex);
navigation->setCurrentRow(0);
```

以上为代码节选，完整构造函数和页面布局见 `demos/containers/stackwidget.cpp`。

- 第一次 `addWidget()` 对应索引 0，第二次对应索引 1；导航条目必须保持相同顺序。如果后续动态排序、插入或删除条目，需要同步维护页面映射。
- 先连接信号，再用 `setCurrentRow(0)` 设置初始导航，确保选中项与当前页面一致。
- QStackedWidget 不提供切换标签，本例由 QListWidget 控制；前一项 QTabWidget 练习则自带选项卡，两者都可以保留未显示页面的输入状态。
- 参数页仅在构造时创建，切换页面只改变可见页面，不会重建 QLineEdit，因此名称输入会保留。
- 页面、导航、输入框和布局由 Qt 父子对象机制管理，无需额外析构函数释放；界面操作须在 GUI 线程执行，发送者或接收者销毁时连接自动断开。

## 文件和学习进度

- 新增 `demos/containers/stackwidget.h / .cpp`，补充构造函数中文注释和索引对应关系说明，修正“设别”的笔误，整理空白与文件末尾换行。
- 根 `CMakeLists.txt` 将源码加入 `learn`；`mainwindow.cpp` 包含头文件并注册页面。
- 更新容器分类 README、根 README 文档索引，以及控件速查中的控件说明和分类汇总。
- 保留已有 `✅ QStackedWidget`，注明已完成个人练习；容器类下一项推进到 QScrollArea。

## 验证

沿用现有 Qt 5.15.2、系统 C++ 编译器和 Ninja 配置，提交前检查 `learn` 目标：

```bash
cmake --build build/qt5 --target learn --parallel 4
```

上述命令执行成功，`learn` 目标编译、链接通过；差异空白检查通过，4 份更新文档中的 37 个本地链接均有效，敏感字段及敏感配置文件名检查未发现匹配。

尚未手动验证真实桌面的列表切换、名称保留和窗口缩放，也未验证 Qt 6 或开发板。建议运行后点击两项导航，确认右侧页面对应；在参数页输入名称，来回切换，确认内容保留。
