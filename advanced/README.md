# Qt 进阶项目浏览器

[14 个项目的说明、实际截图与完整源码](../docs/advanced/README.md) · [运行与验证说明](../docs/advanced/verification.md)

项目页面位于 `demos/io`、`data`、`painting`、`network`、`database`、`multimedia` 和 `projects`。

```bash
cmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4
./build/qt5/advanced/advanced_examples
QT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks
```

修改代码后，重新构建并同步教程与截图：

```bash
python3 advanced/tools/render_projects.py --capture --binary build/qt5/advanced/advanced_examples
python3 advanced/tools/render_projects.py --check
```

`catalog.json` 保存教程元数据；`tools/sample_server.py` 为综合项目提供本机 TCP 数据。
