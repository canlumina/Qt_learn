# 实际运行截图的生成与更新

[返回学习路线](README.md) · [浏览全部效果图](gallery.md)

全部 52 个参考示例的分类教程均包含实际运行截图，菜单和对话框示例另附展开后的图片。阅读教程时即可看到效果，无需先启动程序；需要实际操作时，仍可运行 `widget_examples`。

## 截图来源

图片由项目编译出的 `widget_examples` 运行后生成。程序打开指定控件，进入 Qt 事件循环，等待布局和绘制完成，再使用 `QWidget::grab()` 保存示例页面。对话框调用原有按钮的信号槽打开，菜单使用实际 QMenu 对象展开后捕获。

截图保存在 `docs/basic/images/<分类>/`，与文档一同维护。它们不依赖外部图床，也不是根据代码绘制的示意图。截图仅包含右侧示例区域或弹出窗口，不包含整个浏览器导航、操作系统桌面和系统标题栏。

生成时使用 Qt 自带的 offscreen 平台、Fusion 样式、100% 缩放及 `Noto Sans CJK SC` 字体，不需要 Xvfb、截图软件或 Python 图形库。字体须由系统提供；可以用 `fc-match 'Noto Sans CJK SC'` 检查，缺少时可安装 Ubuntu 的 `fonts-noto-cjk`。日期、时间、系统字体列表和模拟进度会随运行环境变化，截图不要求逐字节可复现。

## 一次更新全部截图和文档

在工程根目录执行。当前已有 Qt 5.15.2 构建配置：

```bash
cmake --build build/qt5 --target widget_examples --parallel 4
python3 examples/basic/tools/capture_screenshots.py --binary build/qt5/examples/basic/widget_examples
python3 examples/basic/tools/render_docs.py
python3 examples/basic/tools/capture_screenshots.py --check
python3 examples/basic/tools/render_docs.py --check
```

使用 Qt 6 时，将构建目录替换为对应的 `build/qt6` 或 `build/qt6-local`，并把 `--binary` 指向该目录下的 `examples/basic/widget_examples`。首次使用某个构建目录时，先运行相应的 CMake 配置预设。

先构建，再截图，最后同步文档。批量截图脚本会依次启动全部 52 个示例；任意示例无法启动、预期弹窗未出现、图片无法保存或超时，脚本都会以非零状态退出。截图不执行文件保存、设备操作或模拟确认；文件选择器在临时示例目录中展示两个测试文件，对话框捕获后取消退出。

## 打开指定示例或单独导出

正常桌面运行可以直接定位控件：

```bash
./build/qt5/examples/basic/widget_examples --example QSlider
```

单独导出实际界面，用于调试图片：

```bash
QT_QPA_PLATFORM=offscreen ./build/qt5/examples/basic/widget_examples \
  --example QSlider --screenshot /tmp/qslider.png
```

存在菜单或对话框的控件会额外生成同名的 `-popup.png`。单独导出不更新正式文档清单；需要更新文档时运行完整的批量命令。未知控件或缺失参数会报错并返回非零状态。

## 校验和维护

`images/manifest.json` 记录控件名称、运行时 Qt 版本、平台、样式、字体、图片尺寸、状态说明，以及源码和图片的 SHA-256 摘要。以下检查不启动图形程序：

```bash
python3 examples/basic/tools/capture_screenshots.py --check
python3 examples/basic/tools/render_docs.py --check
```

检查覆盖全部 52 个控件、弹窗截图完整性、PNG 尺寸与摘要，以及当前源码是否与截图清单一致。源码变化后，检查会提示重新构建和截图，防止教程展示旧效果。它不能代替交互测试，也不能独立证明二进制一定来自最新源码，因此生成前必须完成构建。

`render_docs.py` 从源码、catalog.json 和截图清单生成八篇分类教程、分类目录 README、学习路线及效果图总览。请修改生成脚本或元数据后再重新生成，避免直接修改这些生成文档后被覆盖。

截图展示的是桌面 Qt offscreen 渲染效果。实际桌面主题、原生文件选择器、窗口浮动和开发板字体可能不同；拖动、快捷键和硬件环境仍需分别测试。
