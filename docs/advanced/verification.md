# 进阶项目构建、运行与验证

[项目索引](README.md) · [学习路线](Qt进阶学习路线.md) · [工程首页](../../README.md)

## 构建和运行单个项目

在 Qt Creator 中直接打开所选项目的 `CMakeLists.txt`，选择已安装相应模块的 Qt Kit，然后构建运行。项目目录包含程序入口和完整实现，复制整个目录即可在仓库外使用。

以下命令从仓库根目录构建 01 文本编辑器。将 Qt 安装路径替换为自己的位置，或使用 CMake 能自动找到的 Qt。

```bash
cmake -S examples/advanced/io/01-text -B build/advanced/01-text/build \
  -DCMAKE_PREFIX_PATH="/home/yangcan/program/Qt/5.15.2/gcc_64"
cmake --build build/advanced/01-text/build
./build/advanced/01-text/build/textfiledemo
```

各项目使用 CMake 3.19 或更高版本和支持 C++17 的编译器。切换 Qt 主版本时使用不同的构建目录。

| 项目 | Qt 模块及运行依赖 |
| --- | --- |
| 01～06 文件、配置、表格、绘图 | Widgets |
| 07～09 TCP、HTTP、UDP | Widgets、Network |
| 10～11 SQLite、历史查询 | Widgets、Sql、QSQLITE 运行时插件 |
| 12 音频 | Widgets、Multimedia |
| 13 视频 | Widgets、Multimedia、MultimediaWidgets |
| 14 综合采集 | Widgets、Network、Sql、QSQLITE 运行时插件 |

关闭文本编辑器时，可以保存、丢弃或继续编辑。关闭综合采集窗口时，程序先停止采集并提交待写数据，写入失败则保留窗口供重试。

## 数据文件放在哪里

默认通过 `QStandardPaths::AppLocalDataLocation` 获取数据目录，应用组织名为 `QtLearn`，应用名沿用 `advanced_examples`，因此原浏览器写入的日志、配置和 SQLite 文件仍可读取。在常见 Linux 桌面配置中，通常位于 `~/.local/share/QtLearn/advanced_examples/`；配置页与日志页会显示实际使用的路径。

| 项目 | 文件与写入时机 |
| --- | --- |
| 01 文本 | 用户选择的文件，点击保存后写入；最大读取 2 MiB 的有效 UTF-8 普通文件 |
| 02 日志 | `samples.log`，点击追加或开始后追加；可另选路径 |
| 03 配置 | `configuration.ini`，点击保存 INI 后写入；JSON 由用户选择导入、导出路径 |
| 04 表格、05 画布 | CSV、PNG 均通过保存对话框选择路径 |
| 10、11 数据库 | 共用 `samples.sqlite`，点击打开、查询或写入操作后创建连接与表 |
| 12 音频 | `test-tone.wav`，点击生成测试 WAV 后创建；需再点击播放 |
| 14 综合采集 | 独立的 `acquisition.sqlite`，开始采集或查询历史时打开；采样每秒事务提交 |

可通过环境变量将本次运行的数据放到自己的练习目录：

```bash
LEARN_ADVANCED_DATA_DIR=/tmp/qt-advanced-practice \
  ./build/advanced/02-log/build/logfiledemo
```

截图工具为每个程序指定临时数据目录并隔离配置。

数据库表字段为 `id / time_ms / channel / value`，时间保存为非负的 Unix 毫秒时间戳，界面按本地时区显示。通道为 1～80 字符，值为有限的 0～100 数字。10 和 11 共用数据便于对照增删改查与历史分页；14 使用独立数据库，避免将业务采集与前两项练习数据混在一起。

## 本机网络练习

07 TCP：依次点击“启动本机服务端”“连接”“发送”或“分段发送”。服务端仅监听回环地址，端口自动分配，页面会填入端口。输入一行 JSON，观察服务端解析和客户端回显。连接超时为 3 秒；单个 JSON 行上限 64 KiB，发送积压限制为 128 KiB。

08 HTTP：点击“启动本机接口”，再点击 GET；路径 `/json` 返回有效 JSON，改为 `/invalid` 测试解析错误，改为 `/error` 测试 HTTP 500。请求支持取消、5 秒超时与 256 KiB 响应限制。内置测试接口使用回环地址。

09 UDP：点击“绑定本机端点”“发送数据报”，查看端点地址、端口与收到的文字。两端使用本机临时端口，先观察数据报边界，再学习远端地址配置；当前页面不演示广播或多播。

14 综合采集：先运行数据源，再在页面选择“TCP 客户端”，填写数据源打印的端口并开始。脚本默认只允许本机连接，发送完一轮后退出；下一次采集前重新启动：

```bash
python3 examples/advanced/projects/14-acquisition/sample_server.py --port 5000 --split
```

`5000` 是可修改的练习端口，如被占用可换用 `--port 0` 自动分配。`--split` 将每条消息分两次发送，用来观察 TCP 分段与业务消息的区别。另可配置 `--count 100 --interval 0.1`。脚本最多等一个客户端 60 秒，发送超时为 5 秒。

```json
{"channel":"CH1","value":42.5}
```

每个对象后必须有换行符 `\n`。采集页按本机接收时间记录数据，表格和曲线最多显示 300 条，待写队列上限 1000 条。点击“停止并保存 / 重试”提交余量，再查看最近 200 条历史或导出当前表格。

## 截图与教程同步

从仓库根目录运行以下命令。工具逐个配置和构建独立项目，启动程序捕获截图，并更新教程及目录 README。生成整套截图需要安装表中列出的全部 Qt 模块。

```bash
python3 examples/advanced/tools/render_projects.py --capture \
  --qt-prefix /home/yangcan/program/Qt/5.15.2/gcc_64
python3 examples/advanced/tools/render_projects.py --check
```

已有构建时，可通过 `--capture --build-dir <目录>` 使用该目录下的 `<项目编号>/build/<可执行文件>`。也可给单个程序传入 `--screenshot /tmp/example.png` 捕获它的实际启动界面。基础控件的截图有自己的更新流程。 [基础控件截图说明](../basic/screenshots.md)

## 验证范围

将每个项目目录的构建输入复制到仓库外，分别配置、编译并链接。Qt 5.15.2 全部 14 个通过，并运行每个二进制生成实际启动截图。Qt 6.11.1 的 12 个非多媒体项目单独构建通过。本机 Qt 6 安装缺少 Multimedia 和 MultimediaWidgets，音视频项目用 Qt 5.15.2 验证了构建和启动界面。真实设备播放和开发板运行仍需验证。

原有的功能回归检查移到 `tests/advanced/`。测试工程单独配置，由 CTest 运行，使用 Qt Test 和临时数据目录。文本读写、日志、配置、CSV、曲线、本机网络、SQLite 和采集共 10 个检查目标均在 Qt 5.15.2 下通过。

```bash
cmake -S tests/advanced -B build/advanced-tests \
  -DCMAKE_PREFIX_PATH="/home/yangcan/program/Qt/5.15.2/gcc_64"
cmake --build build/advanced-tests
ctest --test-dir build/advanced-tests --output-on-failure
```

综合采集保持小批量 GUI 线程实现，后台线程、日志轮转和历史清理是后续练习。目录调整和检查记录见开发日志。 [目录调整记录](../logs/2026-12-02-29-目录归档与进阶项目独立构建.md)
