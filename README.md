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

## 代码目录

| 目录 | 内容 | 运行方式 |
| --- | --- | --- |
| [demos/](demos/) | 个人控件练习，按按钮、输入、布局、显示和容器分类 | 构建并运行 `learn` |
| [examples/basic/](examples/basic/README.md) | 52 个基础控件参考示例 | 构建并运行 `widget_examples` |
| [examples/advanced/](examples/advanced/README.md) | 按七个专题整理的 14 个进阶 CMake 工程 | 打开所选项目自己的 `CMakeLists.txt` |

## 文档入口

| 目录 | 内容 |
| --- | --- |
| [docs/basic/](docs/basic/README.md) | 基础控件分类教程、完整代码和实际运行截图 |
| [docs/advanced/](docs/advanced/README.md) | 进阶学习路线、分专题教程和独立构建说明 |
| [docs/reference/](docs/reference/Qt基本控件速查.md) | 控件速查及学习进度 |
| [docs/logs/](docs/logs/README.md) | 按时间排列的开发日志 |

[全部文档](docs/README.md) · [基础控件效果图](docs/basic/gallery.md)

## 运行进阶示例

在 Qt Creator 中打开所选项目目录的 `CMakeLists.txt`，选择包含相应模块的 Qt Kit。也可从仓库根目录执行以下命令，以本机 Qt 5.15.2 构建文本编辑器。

```bash
cmake -S examples/advanced/io/01-text -B build/advanced/01-text/build \
  -DCMAKE_PREFIX_PATH="/home/yangcan/program/Qt/5.15.2/gcc_64"
cmake --build build/advanced/01-text/build
./build/advanced/01-text/build/textfiledemo
```

每个进阶项目目录都包含自己的程序入口和全部实现。可以将整个目录复制到仓库外单独构建。其他项目的命令和模块要求见[进阶构建说明](docs/advanced/verification.md)。
