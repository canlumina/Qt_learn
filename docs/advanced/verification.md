# 进阶项目：构建、运行与验证

日期：2026-12-01

[返回项目索引](README.md) · [学习路线](../Qt进阶学习路线.md) · [工程说明](../../README.md)

## 构建与入口

14 个项目注册在独立的 `advanced_examples` 中，基础控件练习仍使用 `learn`，原参考库使用 `widget_examples`。页面源码位于七个专题目录，每个项目一对 `.h/.cpp`；共享文件操作、协议与存储代码位于 `advanced/common/`。

当前已验证的环境为 Ubuntu 24.04、Qt 5.15.2、系统 C++ 编译器及 Ninja。在仓库根目录执行：

```bash
cmake --preset qt5-desktop
cmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4
./build/qt5/advanced/advanced_examples
```

浏览器左侧选择项目，页面按需创建，切换后保留已有页面的状态。音视频页面切走时停止播放；日志和采集任务需用各自的暂停或停止按钮结束。退出程序时，文本编辑器询问未保存修改，采集页尝试提交待写数据，失败则保留窗口供重试。

```bash
# 列出当前构建包含的项目
./build/qt5/advanced/advanced_examples --list

# 直接选择一个项目
./build/qt5/advanced/advanced_examples --project 01-text
./build/qt5/advanced/advanced_examples --project 14-acquisition

# 在没有桌面显示的环境中运行回归检查
QT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks
```

Qt 6 已编写对应的 UTF-8 和多媒体 API 分支，但本次没有可用的 Qt 6 安装，未编译验证。原 `qt6-local` 预设的路径当前不存在；使用前请先修改成本机实际路径，构建后相应替换上述二进制目录。Qt 5 与 Qt 6 的构建缓存应分开保存。

## 依赖与构建开关

| 开关 | 默认 | 作用与依赖 |
| --- | --- | --- |
| `LEARN_BUILD_ADVANCED` | ON | 根开关；OFF 时不创建进阶目标 |
| `LEARN_ADVANCED_NETWORK` | ON | Network 模块；07 TCP、08 HTTP、09 UDP |
| `LEARN_ADVANCED_DATABASE` | ON | Sql 模块；10 SQLite、11 历史查询；运行还需 QSQLITE 插件 |
| `LEARN_ADVANCED_MULTIMEDIA` | ON | Multimedia 和 MultimediaWidgets 模块；12 音频、13 视频 |
| `LEARN_ADVANCED_TESTS` | ON | 有 Qt Test 模块时创建 `advanced_checks` |

14 综合项目同时依赖 Network 和 Sql。可选模块缺失或关闭时，对应页面不注册，01～06 仍可使用；如果没有 Qt Test，请只构建 `advanced_examples`。基础绘图使用 QPainter，无需 Charts 或 Graphs 模块。

最小依赖构建的实际验证命令：

```bash
cmake -S . -B build/advanced-minimal -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/home/yangcan/program/Qt/5.15.2/gcc_64 \
  -DLEARN_ADVANCED_NETWORK=OFF \
  -DLEARN_ADVANCED_DATABASE=OFF \
  -DLEARN_ADVANCED_MULTIMEDIA=OFF
cmake --build build/advanced-minimal --target advanced_examples advanced_checks --parallel 4
QT_QPA_PLATFORM=offscreen ./build/advanced-minimal/advanced/advanced_checks
```

## 数据文件放在哪里

默认通过 `QStandardPaths::AppLocalDataLocation` 获取数据目录，应用组织名为 `QtLearn`，应用名为 `advanced_examples`。在常见 Linux 桌面配置中，通常位于 `~/.local/share/QtLearn/advanced_examples/`；配置页与日志页会显示实际使用的路径。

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
  ./build/qt5/advanced/advanced_examples
```

回归检查使用自动清理的临时目录；截图工具还隔离配置目录。截图仅打开默认页面，不执行保存、采集或播放。没有任何网络或数据库操作在程序启动时自动开始。

数据库表字段为 `id / time_ms / channel / value`，时间保存为非负的 Unix 毫秒时间戳，界面按本地时区显示。通道为 1～80 字符，值为有限的 0～100 数字。10 和 11 共用数据便于对照增删改查与历史分页；14 使用独立数据库，避免将业务采集与前两项练习数据混在一起。

## 本机网络练习

07 TCP：依次点击“启动本机服务端”“连接”“发送”或“分段发送”。服务端仅监听回环地址，端口自动分配，页面会填入端口。输入一行 JSON，观察服务端解析和客户端回显。连接超时为 3 秒；单个 JSON 行上限 64 KiB，发送积压限制为 128 KiB。

08 HTTP：点击“启动本机接口”，再点击 GET；路径 `/json` 返回有效 JSON，改为 `/invalid` 测试解析错误，改为 `/error` 测试 HTTP 500。请求支持取消、5 秒超时与 256 KiB 响应限制。内置接口仅用于本机教学，不是完整 HTTP 服务器；取消与超时分支另由回归检查中的无响应本机服务验证。

09 UDP：点击“绑定本机端点”“发送数据报”，查看端点地址、端口与收到的文字。两端使用本机临时端口，先观察数据报边界，再学习远端地址配置；当前页面不演示广播或多播。

14 综合采集：先运行数据源，再在页面选择“TCP 客户端”，填写数据源打印的端口并开始。脚本默认只允许本机连接，发送完一轮后退出；下一次采集前重新启动：

```bash
python3 advanced/tools/sample_server.py --port 5000 --split
```

`5000` 是可修改的练习端口，如被占用可换用 `--port 0` 自动分配。`--split` 将每条消息分两次发送，用来观察 TCP 分段与业务消息的区别。另可配置 `--count 100 --interval 0.1`。脚本最多等一个客户端 60 秒，发送超时为 5 秒。

```json
{"channel":"CH1","value":42.5}
```

每个对象后必须有换行符 `\n`。采集页按本机接收时间记录数据，表格和曲线最多显示 300 条，待写队列上限 1000 条。点击“停止并保存 / 重试”提交余量，再查看最近 200 条历史或导出当前表格。

## 已执行的检查

| 范围 | 验证内容 |
| --- | --- |
| 文件与日志 | 中文 UTF-8 往返、无效及不完整编码拒绝、读取失败保留正文、保存失败保留修改标记、日志追加及失败返回 |
| 配置与 CSV | 非法字段整体拒绝、自定义 INI 保存并重新构造恢复、逗号与引号及换行引用 |
| 表格与绘图 | 筛选并排序后删除正确的源数据、曲线 300 点上限、所有页面实际构造并绘制 |
| 网络 | 真实本机 TCP 分段回显、JSON 合帧与超长帧、HTTP 成功/坏 JSON/500/取消/超时、UDP 中文收发 |
| SQLite | 含单引号字段绑定、整批失败回滚、更新、关闭重开后持久化、删除及不存在记录 |
| 综合采集 | 模拟采样停止后落库、TCP 分段及多条消息解析后事务落库 |
| 可选依赖 | 关闭 Network、Sql、多媒体后，基础六项单独构建并运行检查 |

完整版本与最小版本的检查结果，以及原工程回归情况，记录在[本次开发记录](../2026-12-01-28-Qt进阶项目文档与示例.md)。自动检查只覆盖表中行为；保存对话框、取消丢弃编辑等桌面交互仍应按各项目的操作步骤手动检查。

## 运行截图与教程同步

每篇图片来自编译后的真实 Qt 5.15.2 页面，使用 offscreen 平台、Fusion 风格及 Noto Sans CJK SC 字体。捕获默认启动状态，因此文本、网络、数据库和视频区可能为空；这些图不代表真实媒体播放或采样结果。

修改代码后先构建，再更新实际截图、教程代码和分类 README：

```bash
cmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4
python3 advanced/tools/render_projects.py --capture --binary build/qt5/advanced/advanced_examples
python3 advanced/tools/render_projects.py --check
```

只改教程元数据或说明时，也可运行 `python3 advanced/tools/render_projects.py` 生成文档；如果 `catalog.json` 或运行源码发生变化，源码摘要校验会要求先重新构建并捕获。`--check` 只读，检查 14 项覆盖、源码摘要、图片摘要及文档内嵌代码一致性。

根 `CMakeLists.txt` 同时属于原基础参考库的截图摘要，修改后还需按[原截图流程](../examples/screenshots.md)更新与检查；不要手工修改摘要绕过重新运行。

## 当前教学边界

这些是可运行的入门参考实现。绘图、文件和 SQLite 操作都在 GUI 线程，以有界、小批量数据帮助理解流程。采集页的容量控制与失败重试已实现；学习路线中的后台 worker、QThread、高吞吐压测仍是后续练习，尚未实现完整 V4。

日志文件与数据库历史会持续增长，当前没有日志轮转、历史保留策略、数据库迁移或自动重连。CSV 实现面向现有小表格，一次生成整个导出内容。需要处理大文件、海量历史或高频网络输入时，应继续设计分页、流式处理和后台任务。

尚未验证真实扬声器输出、视频编解码、Qt 6 和开发板运行。媒体页已完成当前 Qt 5 的编译、构造和静态绘制，实际播放请用自己的本地小文件检查媒体后端、设备及格式支持。
