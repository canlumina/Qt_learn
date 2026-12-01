# Qt 进阶学习路线：从控件练习到数据采集上位机

日期：2026-12-01

[返回工程说明](../README.md) · [基本控件速查](Qt基本控件速查.md)

## 本阶段目标

已有控件练习可以作为界面基础，接下来围绕完整功能学习：数据从哪里来、怎样解析、如何展示、怎样保存，以及失败时如何恢复。建议用“数据采集上位机”串起文件、表格、曲线、网络和数据库；多媒体先作为独立专题练习。

推荐顺序：**文件读写与配置 → 数据表格 → 自定义绘图与曲线 → 网络通信 → SQLite → 多媒体 → 综合项目**。不要求先写完剩余所有基本控件，有需要时再回查原教程。

以下 14 项已提供可运行的参考 demo，见[项目教程索引](advanced/README.md)，每篇包含用途、操作步骤、实际启动截图与完整代码。文末复选框表示个人复写和验收进度，继续由你完成后更新；参考实现与个人学习进度分别记录。

## 一、文本读写和配置

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 01 小型文本编辑器 | 新建、打开、保存、另存为、未保存标记 | QFile、QTextStream、QSaveFile、QFileDialog、QTextDocument | 中文 UTF-8 文件读写一致；取消选择不改当前内容；保存失败保留修改状态；新建、打开和关闭前可取消丢弃修改 |
| 02 日志记录器 | 定时生成模拟日志、追加文件、暂停和清空显示 | QFile 的追加模式、QDateTime、QTimer、错误提示 | 重启后旧日志仍在；清空显示不删除文件；写入失败可见；界面日志条数有上限 |
| 03 配置读写 | 保存设备名称和采集间隔，导入导出 JSON | QSettings、QJsonDocument、QJsonObject、QStandardPaths | 重启可恢复配置；缺失字段使用默认值；错误 JSON、类型和范围不合法时给出提示；窗口布局保存作为后续练习 |

先区别“文件中的字节”和“编辑器中的文字”。文本示例统一明确使用 UTF-8；二进制文件后续再学习 QByteArray、QDataStream 和格式版本。Qt 5 的 QTextStream 设置编码使用 `setCodec("UTF-8")`，Qt 6 使用 `setEncoding(QStringConverter::Utf8)`，不能直接混用两个版本的接口。[Qt 5 文档](https://doc.qt.io/archives/qt-5.15/qtextstream.html) · [Qt 6 文档](https://doc.qt.io/qt-6/qtextstream.html)

整个文档的替换保存建议用 QSaveFile：检查 `open()`、写入和 `commit()` 的结果，成功后再清除编辑器的修改标记。它通过临时文件写入并提交替换，适合完整文档保存；持续追加日志使用 QFile 的追加模式。[QSaveFile](https://doc.qt.io/qt-6/qsavefile.html)

第一版编辑器可先限定文件大小，例如只加载不超过 2 MiB 的学习用文本，并明确提示限制。之后单独练习逐行读取和后台处理大文件，避免初学时把所有文件都一次加载到界面中。

## 二、表格和数据模型

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 04 采样数据表格 | 显示时间、通道、数值；添加、删除、排序、筛选和导出 | QTableView、QStandardItemModel、QSortFilterProxyModel | 数字按数值排序；筛选后删除的是所选数据；导出规则明确 |

“绘表”建议分成两件事：表格显示记录，曲线或柱状图显示趋势。先用现成模型完成表格，再将数据保存在自定义结构体容器中，通过 QAbstractTableModel 提供给视图。模型保存或访问数据，视图负责展示，这也是后续接入文件、网络和数据库的共同基础。[Model/View](https://doc.qt.io/qt-6/model-view-programming.html)

CSV 导入导出先约定列名、编码、时间格式和小数格式；如果支持带逗号、引号或换行的字段，就要处理引用与转义，不能仅用逗号分割。第一版可以限定格式，并在文档中写清楚。

## 三、绘图、图像和曲线

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 05 自定义画布 | 绘制线、矩形、圆和文字，切换颜色，导出 PNG | QWidget::paintEvent、QPainter、QPen、QBrush、QImage | 遮挡恢复和窗口缩放后仍能重绘；导出失败有提示 |
| 06 模拟实时曲线 | 绘制坐标轴、网格和一条采样曲线，支持开始与暂停 | 坐标映射、QPainterPath、QTimer、有限长度的数据容器 | 曲线随新数据更新；缩放窗口后布局正确；运行时间增长时内存保持有界 |

自定义 QWidget 的绘制放在 `paintEvent()` 中；按钮或定时器修改保存的数据，再调用 `update()` 请求重绘，不直接调用 `paintEvent()`。需要保留的笔迹或采样点存入数据结构或图像，重绘时由这些状态恢复画面。[QPainter](https://doc.qt.io/qt-6/qpainter.html) · [QWidget](https://doc.qt.io/qt-6/qwidget.html)

曲线练习先明确数据范围和画图区范围，将数值映射到像素位置，并处理窗口坐标中向下增长的 Y 轴。第一版仅保留最近 300 个模拟点，先弄懂坐标、刷新和数据容量，再扩展多曲线、缩放和游标。

图表库作为后续选修：Qt Charts 从 Qt 6.10 起弃用，官方对新项目推荐 Qt Graphs。现有 Qt 5 Widgets 工程可以按实际需求研究 Qt Charts，但先确认模块安装情况。Qt 6 使用 Qt Graphs 时，需要额外评估 Qt Quick 的集成及目标板图形环境，不能直接当成 QChartView 的原样替换。[Qt Charts](https://doc.qt.io/qt-6/qtcharts-index.html) · [Qt Graphs](https://doc.qt.io/qt-6/qtgraphs-index.html)

## 四、网络编程

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 07 TCP 通信助手 | 在本机启动服务端和客户端，连接、发送、接收、断开 | QTcpServer、QTcpSocket、readyRead、状态和错误信号 | 连接状态与按钮一致；对端关闭能恢复；连续多条和分段消息均正确解析 |
| 08 HTTP JSON 客户端 | 请求可配置的接口，展示解析结果，支持取消 | QNetworkAccessManager、QNetworkReply、QJsonDocument | 处理连接失败、HTTP 状态、无效 JSON、超时和取消；请求对象正确释放 |
| 09 UDP 收发器（选修） | 在本机两个端点之间发送和接收数据报 | QUdpSocket、bind、readDatagram、writeDatagram | 展示每个数据报的来源和内容；绑定失败有提示；了解协议本身不保证交付和顺序 |

TCP 是字节流，一次 `readyRead()` 不代表一条完整业务消息。第一版可以使用“每行一个 JSON 对象”的协议：累积接收缓冲区，遇到换行才解析一条，未结束部分留待下次；同时约定单条消息和缓冲区大小上限。之后再练习长度头协议。[Qt 网络编程](https://doc.qt.io/qt-6/qtnetwork-programming.html)

界面使用异步信号槽处理网络操作，避免在 GUI 线程调用阻塞的 `waitForConnected()`、`waitForReadyRead()` 或持续等待循环。连接和请求超时先用定时器管理；QNetworkReply 结束后按其生命周期规则释放。HTTP 练习可先连本机测试服务，再接真实接口。[Qt 网络编程](https://doc.qt.io/qt-6/qtnetwork-programming.html) · [QNetworkAccessManager](https://doc.qt.io/qt-6/qnetworkaccessmanager.html)

## 五、SQLite 数据库

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 10 SQLite 记录管理 | 创建本地数据库和表，增加、查询、修改、删除记录 | QSqlDatabase、QSqlQuery、SQL 基础、参数绑定 | 重启后记录保留；含单引号的文本正常处理；建库或执行失败有提示 |
| 11 历史数据查询 | 按时间和通道筛选，分页查看，导出，批量写入 | QSqlQueryModel 或自定义模型、事务、索引 | 查询结果准确；批量写入失败能回滚；不会一次加载全部历史记录 |

Qt 的 `QSQLITE` 驱动对应 SQLite 3。建议先通过 Qt Sql 学 SQL 和连接管理，再另做原生 `sqlite3_open()`、`sqlite3_prepare_v2()` 等 C API 对照练习；这两个方向无需在第一个 demo 中混合。[SQL 驱动](https://doc.qt.io/qt-6/sql-driver.html)

输入值使用 `prepare()` 和 `bindValue()` 绑定；批量写入使用事务，并检查执行、提交和回滚结果。每个练习使用自己的命名连接，清理时先销毁使用它的查询和模型，再释放连接句柄并移除连接。后续放到工作线程时，在该线程创建并使用自己的连接，不直接跨线程共享现有连接。[QSqlQuery](https://doc.qt.io/qt-6/qsqlquery.html) · [QSqlDatabase](https://doc.qt.io/qt-6/qsqldatabase.html)

综合项目可以使用 `samples` 表，字段先限定为自增编号、通道、采样时间和数值；时间戳和显示时区采用统一约定。索引先根据实际查询条件添加，再通过数据量增长的对比实验理解作用。

## 六、多媒体

| 练习 | 主要功能 | 学习重点 | 完成标准 |
| --- | --- | --- | --- |
| 12 本地音频播放器 | 打开、播放、暂停、停止，音量和进度控制 | QMediaPlayer、播放状态、时长、位置和错误信号 | 有效音频可以播放；不支持的文件给出原因；拖动进度不与自动更新相互干扰 |
| 13 本地视频播放器 | 在上一练习基础上显示视频，调整尺寸 | QVideoWidget、视频输出、媒体状态 | 视频可见且比例合理；关闭和切换文件正常；缺少后端时明确提示 |

Qt 5 与 Qt 6 多媒体接口差异较大，写 demo 前先固定实际版本。Qt 6 的常见播放组合是 QMediaPlayer、QAudioOutput 和 QVideoWidget；不要把 Qt 5 教程的接口直接拼到 Qt 6 代码中。[Qt Multimedia](https://doc.qt.io/qt-6/qtmultimedia-index.html) · [QMediaPlayer](https://doc.qt.io/qt-6/qmediaplayer.html)

多媒体最后学习，先用本地小文件，之后再考虑摄像头和网络媒体。编译通过只能验证 API 和链接，真实播放仍要检查音频设备、媒体后端、编解码支持和目标板性能。[Qt Multimedia 平台与后端说明](https://doc.qt.io/qt-6/qtmultimedia-index.html#target-platform-and-backend-notes)

## 七、综合项目：模拟数据采集上位机

| 版本 | 新增能力 | 复用前面的练习 |
| --- | --- | --- |
| V1 | 定时生成模拟采样，表格和曲线同步显示 | 配置、数据模型、自定义曲线 |
| V2 | 从 TCP 服务端接收采样，增加连接状态和错误提示 | TCP、JSON 解析、接收缓冲 |
| V3 | 批量存入 SQLite，查询历史并导出文件 | 事务、历史查询、文本导出 |
| V4 | 增加取消、容量控制和必要的后台任务 | 状态管理、线程和资源生命周期 |

这里的多媒体播放器保持独立，不为串联知识强行塞进采集程序。后续有摄像头监控或告警音需求时再接入。

[14 综合采集参考实现](advanced/14-acquisition.md)已经串起模拟/TCP 输入、实时表格与曲线、每秒事务落库、最近 200 条历史及 CSV 导出，并限制显示和待写队列容量。当前仍在 GUI 线程处理小批量数据，没有实现后台 worker；V4 的线程部分继续作为后续扩展。

遇到卡顿时，先区分原因：网络异步等待、文件读写、数据库查询、CPU 计算和界面绘制采用的处理方法不同。先用有限数据和定时器学清流程，再针对实际耗时点学习 worker 对象与 QThread；工作线程通过信号传递结果，由 GUI 线程更新控件。

## 当前工程的组织

沿用每个学习页面一对 `.h/.cpp`，已按专题创建以下目录，分类说明中有对应的项目文档入口：

```text
demos/
  io/          # 文本、日志、配置
  data/        # 表格、数据模型
  painting/    # 画布、图像、曲线
  network/     # TCP、HTTP、UDP
  database/    # SQLite
  multimedia/  # 音频、视频
  projects/    # 综合数据采集
advanced/
  common/      # 文件与导出、JSON 行协议、SQLite 存储
  tests/       # 有 Qt Test 时构建回归检查
  tools/       # 教程与截图同步、本机 TCP 采样服务
```

14 个项目由独立的 `advanced_examples` 加载，基础控件练习保留在 `learn`。共享协议、导出和数据库逻辑单独拆出，曲线与媒体控制在相应 `.h/.cpp` 中复用。每个目录都有 README，教程内贴出项目完整源码，共享部分见[辅助代码说明](advanced/common.md)。

| 功能 | 所需 Qt 模块 |
| --- | --- |
| 文件、日志、JSON、配置 | Core；学习页面使用 Widgets |
| 数据表格、自定义画布 | Core、Gui、Widgets |
| TCP、UDP、HTTP | Network，以及学习页面所需模块 |
| SQLite | Sql，以及运行时的 QSQLITE 驱动插件 |
| 音频 | Multimedia，以及学习页面所需模块 |
| 视频 | Multimedia、MultimediaWidgets，以及学习页面所需模块 |

`advanced/CMakeLists.txt` 已按模块添加可选依赖。关闭 Network、Sql 或多媒体，或本机没有安装对应模块时，程序跳过对应页面，保留基础六项；综合采集同时要求 Network 和 Sql。构建命令、开关和数据目录见[运行与验证说明](advanced/verification.md)。

本次使用 Qt 5.15.2 实际构建全部进阶项目，并运行本机网络和 QSQLITE 事务、持久化检查。多媒体仅验证编译、页面构造和绘制，尚未验证真实播放。README 的 Qt 6.12.0 路径本次未找到，使用 Qt 6 前应先确认安装位置；Qt 6 和开发板尚未验证。

## 个人复写进度

14 个参考实现均已提供；以下仍表示你亲自复写并按标准验收的状态。

- [ ] 01 文本编辑器
- [ ] 02 日志记录器
- [ ] 03 配置与 JSON
- [ ] 04 采样数据表格
- [ ] 05 自定义画布
- [ ] 06 模拟实时曲线
- [ ] 07 TCP 通信助手
- [ ] 08 HTTP JSON 客户端
- [ ] 09 UDP 收发器（选修）
- [ ] 10 SQLite 记录管理
- [ ] 11 历史数据查询
- [ ] 12 音频播放器
- [ ] 13 视频播放器
- [ ] 14 综合数据采集项目

每次只推进一个练习：先明确功能和失败场景，运行参考代码，再修改一个参数或交互，最后自己复写。开发记录应说明用途、关键 API、数据流、完整代码入口、运行截图、验证结果与尚未验证的环境；完成后同步本页进度和根 README。

**建议现在从 01 文本编辑器开始。**它可以接在已有 QPlainTextEdit 练习后面，先完成“打开和保存”，再补“另存为、修改标记和离开前提示”，每一步都可以独立验证。
