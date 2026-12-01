# Qt_learn

Qt Widgets 控件学习示例，采用左侧目录、右侧示例页面的结构。

## 本机开发（Qt 6.12.0）

`qt6-local` 预设使用 `/home/yangcan/Qt/6.12.0/gcc_64`、系统 GCC 13.3
和 Qt 安装目录中的 Ninja，以 Debug 模式构建：

Ubuntu 首次配置若提示缺少 `WrapOpenGL`，先安装开发依赖：

```sh
sudo apt-get install libgl-dev libopengl-dev
```

```sh
cmake --preset qt6-local
cmake --build --preset qt6-local --parallel
./build/qt6-local/learn
```

在支持 CMake Presets 的 IDE 中选择 `Qt 6.12.0 (local GCC 13.3)` 配置预设，
构建目标选择 `learn`。构建目录会生成 `compile_commands.json`，供 clangd 等工具使用。
本机路径配置在 `cmake/toolchain-qt6-local.cmake`，更换安装位置时修改该文件。

VS Code 中按 `Ctrl+Shift+B` 运行默认的 `Qt: build local` 任务，会先配置再编译。
CMake Tools 的配置预设和构建预设均建议选择 `qt6-local`。
原“使用工具链文件配置预设”已兼容本机工具链；若旧缓存报找不到 Ninja，
执行 `cmake --fresh --preset "使用工具链文件配置预设"`。
`.vscode/` 配置按项目现有忽略规则仅保存在本机。

## 示例目录

- `examples/`：剩余 52 个不同类的独立参考示例，每类一对 `.h/.cpp`，运行目标为 `widget_examples`；[建议学习路线、运行截图与完整代码教程](docs/examples/README.md)，也可直接[浏览全部效果图](docs/examples/gallery.md)。

- `demos/buttons/`：QPushButton、QRadioButton、QCheckBox、QCommandLinkButton、QDialogButtonBox。
- `demos/inputs/`：QComboBox、QLineEdit、QSpinBox、QTextEdit、QPlainTextEdit；后续的输入控件也放这里，新增方法见 [目录说明](demos/inputs/README.md)。
- `demos/layouts/`：QVBoxLayout、QHBoxLayout、QGridLayout、QFormLayout，练习纵向/横向排列、网格定位与跨列、表单换行、控件伸缩及输入回显；新增方法见 [目录说明](demos/layouts/README.md)。
- `demos/display/`：QLabel、QProgressBar、QGraphicsView、QFrame，练习文字与图片显示、模拟进度、图形交互、带边框容器与水平分隔线；新增方法见 [目录说明](demos/display/README.md)。
- `demos/containers/`：QWidget、QGroupBox、QTabWidget、QStackedWidget、QDockWidget、QMdiArea，练习参数区域整体启用或禁用、独立单选分组、可勾选分组框、选项卡分页、列表导航、日志面板停靠及显示切换，以及多文档子窗口的新建、平铺与层叠；新增方法见 [目录说明](demos/containers/README.md)。
- 进阶项目按专题放在 `demos/io/`、`demos/data/`、`demos/painting/`、`demos/network/`、`demos/database/`、`demos/multimedia/`、`demos/projects/`，共 14 个参考 demo；入口是独立的 [advanced_examples](advanced/README.md)，每个项目保持一对 `.h/.cpp`。

各示例保持独立的 `.h/.cpp`，构建文件中显式列出源码。基础练习由 `learn` 主窗口通过 `addDemo()` 注册，进阶项目由 `advanced/advancedwindow.cpp` 的项目表注册。历史学习日志中的 `demos/xxx` 路径现已迁移为 `demos/buttons/xxx`。

## 运行进阶项目

当前环境已用 Qt 5.15.2 验证，可直接使用现有预设：

```bash
cmake --preset qt5-desktop
cmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4
./build/qt5/advanced/advanced_examples
# 单独打开文本编辑器
./build/qt5/advanced/advanced_examples --project 01-text
QT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks
```

从[项目教程索引](docs/advanced/README.md)依次学习文件与配置、表格、绘图、网络、SQLite、多媒体和综合采集。每篇提供用途、操作步骤、实际启动截图、完整代码及继续练习。可选模块、数据目录和验证范围见[运行说明](docs/advanced/verification.md)。Qt 6 的配置路径需按本机安装调整，本次未验证 Qt 6。

## 学习文档

- [Qt 进阶学习路线](docs/Qt进阶学习路线.md)：从文本读写、数据表格与绘图，到网络、SQLite、多媒体及综合数据采集项目，附分阶段功能与验收清单。
- [14 个进阶项目教程](docs/advanced/README.md)：每项目一篇文档，附实际启动截图、完整 `.h/.cpp`、操作步骤与练习题。
- [进阶项目运行与验证说明](docs/advanced/verification.md)：构建开关、本机网络联调、数据目录和验证边界。
- [进阶项目文档与示例开发记录](docs/2026-12-01-28-Qt进阶项目文档与示例.md)。
- [剩余控件学习路线与示例教程](docs/examples/README.md)：用途、常用方式、操作步骤、实际运行截图，以及全部 `.h/.cpp` 代码。
- [全部示例效果图](docs/examples/gallery.md)：按八个分类浏览 52 个示例的运行界面；[截图更新方法](docs/examples/screenshots.md)。
- [示例运行截图与文档同步开发记录](docs/2026-12-01-26-examples运行截图与文档同步.md)。
- [分类示例库开发记录](docs/2026-11-23-11-剩余控件分类示例.md)：覆盖范围和验证结果。

- [Qt Widgets 基本控件速查](docs/Qt基本控件速查.md)：按分类整理的控件说明，带学习进度标记
- [模块化拆分：每个控件一对文件](docs/2026-11-13-01-模块化拆分.md)
- [QRadioButton：用样式表换成开关图片](docs/2026-11-13-02-QRadioButton与资源文件.md)
- [QCheckBox：三态切换与图片样式](docs/2026-11-14-03-QCheckBox三态与样式表.md)
- [QCommandLinkButton：点击按钮打开本地目录](docs/2026-11-14-04-QCommandLinkButton打开目录.md)
- [QDialogButtonBox：标准按钮与自定义按钮](docs/2026-11-14-05-QDialogButtonBox标准与自定义按钮.md)
- [QComboBox：选择项变化时输出当前省份](docs/2026-11-14-06-QComboBox选中项切换.md)
- [QLineEdit：读取输入的文本并显示](docs/2026-11-16-07-QLineEdit读取输入文本.md)
- [QSpinBox：用数值框调节窗口不透明度](docs/2026-11-17-08-QSpinBox调节窗口不透明度.md)
- [QTextEdit：多行文本的全选与清除](docs/2026-11-23-09-QTextEdit全选与清除.md)
- [QTextEdit：富文本编辑器、查找与撤销](docs/2026-11-23-10-QTextEdit富文本编辑器.md)
- [QPlainTextEdit：读取本地文本与只读切换](docs/2026-11-24-12-QPlainTextEdit读取文本.md)
- [QVBoxLayout：纵向排列与编辑区伸缩](docs/2026-11-25-13-QVBoxLayout纵向布局.md)
- [QHBoxLayout：横向排列与输入回显](docs/2026-11-25-14-QHBoxLayout横向布局.md)
- [QGridLayout：通道参数与跨列说明](docs/2026-11-26-15-QGridLayout网格布局.md)
- [QFormLayout：参数表单与换行策略](docs/2026-11-27-16-QFormLayout表单布局.md)
- [QLabel：可复制文字与色块图片切换](docs/2026-11-27-17-QLabel文字与图片显示.md)
- [QProgressBar：模拟进度、忙碌模式与重新开始](docs/2026-11-28-18-QProgressBar进度与忙碌模式.md)
- [QGraphicsView：图形选择、拖动与视图缩放](docs/2026-11-28-19-QGraphicsView图形拖动与缩放.md)
- [QFrame：带边框容器与水平分隔线](docs/2026-11-28-20-QFrame边框与分隔线.md)
- [QWidget：参数区域整体启用与禁用](docs/2026-11-28-21-QWidget参数区域启用与禁用.md)
- [QGroupBox：独立单选分组与可勾选配置区域](docs/2026-11-29-22-QGroupBox单选分组与整体禁用.md)
- [QTabWidget：选项卡配置与当前页回显](docs/2026-11-29-23-QTabWidget选项卡与页面切换.md)
- [QStackedWidget：导航列表切换概览与参数页](docs/2026-11-29-24-QStackedWidget导航与页面切换.md)
- [QDockWidget：日志面板停靠与显示切换](docs/2026-11-29-25-QDockWidget停靠与显示切换.md)
- [QMdiArea：临时文档子窗口的新建、平铺与层叠](docs/2026-12-01-27-QMdiArea多文档与窗口排列.md)
