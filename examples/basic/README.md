# Qt Widgets 分类参考示例

独立程序 `widget_examples`，覆盖原控件速查中未标记的 52 个类。每个示例各有一个 `.h` 和一个 `.cpp`，按类型放在本目录子文件夹。

[学习路线、运行截图和完整代码教程](../../docs/basic/README.md) · [全部效果图](../../docs/basic/gallery.md)

| 分类目录 | 示例数量 |
| --- | --- |
| [按钮](buttons/README.md) | 1 |
| [输入控件](inputs/README.md) | 10 |
| [显示控件](display/README.md) | 7 |
| [布局](layouts/README.md) | 6 |
| [容器](containers/README.md) | 9 |
| [列表、表格与树](items/README.md) | 6 |
| [主窗口](windows/README.md) | 6 |
| [对话框](dialogs/README.md) | 7 |

```bash
cmake --preset qt6-desktop
cmake --build build/qt6 --target widget_examples --parallel 4
./build/qt6/examples/basic/widget_examples
```

源码清单显式写在 `CMakeLists.txt`；`catalog.json` 保存用途、常用 API 和练习说明，不在运行时加载。`exampleswindow.cpp` 注册页面，`main.cpp` 启动浏览器。

每个控件的教程都包含实际运行截图；菜单和对话框另附展开后的界面。文档代码直接读取实际文件，截图来自运行中的 QWidget。修改 demo 后，先构建再更新图片与文档：

```bash
cmake --build build/qt6 --target widget_examples --parallel 4
python3 examples/basic/tools/capture_screenshots.py --binary build/qt6/examples/basic/widget_examples
python3 examples/basic/tools/render_docs.py
python3 examples/basic/tools/render_docs.py --check
```

截图生成使用 Qt offscreen 平台，不需要打开桌面窗口。[完整截图说明](../../docs/basic/screenshots.md)包含 Qt 5 命令及检查方式。

已有 demo 保留在 `demos/`。✅ 表示已有示例可参考，不表示已经学完；建议依次操作、修改并独立复写。
