# Qt 进阶项目教程

[返回学习路线](../Qt进阶学习路线.md) · [运行与验证说明](verification.md)

14 个参考项目均有一对 `.h/.cpp`、实际启动界面截图、用途说明、步骤、边界及练习题。参考代码存在不等于你已经独立学完；个人复写进度仍记录在学习路线中。

```bash
cmake --preset qt5-desktop
cmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4
./build/qt5/advanced/advanced_examples
QT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks
```

在 Qt 6 中替换为对应构建目录。网络、数据库、多媒体模块按可用性选择构建；缺少模块时相应项目不出现在程序中，基础项目继续可用。详见 [构建开关](verification.md)。

| 项目 | 分类 | 源码 |
| --- | --- | --- |

| [01-text UTF-8 文本编辑器](01-text.md) | 文件与配置 | [h](../../demos/io/textfiledemo.h) / [cpp](../../demos/io/textfiledemo.cpp) |

| [02-log 追加日志记录器](02-log.md) | 文件与配置 | [h](../../demos/io/logfiledemo.h) / [cpp](../../demos/io/logfiledemo.cpp) |

| [03-config INI 配置与 JSON 导入导出](03-config.md) | 文件与配置 | [h](../../demos/io/configdemo.h) / [cpp](../../demos/io/configdemo.cpp) |

| [04-table 采样数据表格与 CSV](04-table.md) | 数据表格 | [h](../../demos/data/sampletabledemo.h) / [cpp](../../demos/data/sampletabledemo.cpp) |

| [05-canvas 自定义画布与 PNG 导出](05-canvas.md) | 绘图与曲线 | [h](../../demos/painting/canvasdemo.h) / [cpp](../../demos/painting/canvasdemo.cpp) |

| [06-curve 有限容量实时曲线](06-curve.md) | 绘图与曲线 | [h](../../demos/painting/livecurvedemo.h) / [cpp](../../demos/painting/livecurvedemo.cpp) |

| [07-tcp TCP 通信助手与 JSON 行协议](07-tcp.md) | 网络通信 | [h](../../demos/network/tcpdemo.h) / [cpp](../../demos/network/tcpdemo.cpp) |

| [08-http 异步 HTTP JSON 客户端](08-http.md) | 网络通信 | [h](../../demos/network/httpdemo.h) / [cpp](../../demos/network/httpdemo.cpp) |

| [09-udp 本机 UDP 数据报](09-udp.md) | 网络通信 | [h](../../demos/network/udpdemo.h) / [cpp](../../demos/network/udpdemo.cpp) |

| [10-sqlite SQLite 记录增删改查](10-sqlite.md) | SQLite 数据库 | [h](../../demos/database/sqlitedemo.h) / [cpp](../../demos/database/sqlitedemo.cpp) |

| [11-history 历史数据分页与批量事务](11-history.md) | SQLite 数据库 | [h](../../demos/database/historydemo.h) / [cpp](../../demos/database/historydemo.cpp) |

| [12-audio 本地音频播放器](12-audio.md) | 多媒体 | [h](../../demos/multimedia/audioplayerdemo.h) / [cpp](../../demos/multimedia/audioplayerdemo.cpp) |

| [13-video 本地视频播放器](13-video.md) | 多媒体 | [h](../../demos/multimedia/videoplayerdemo.h) / [cpp](../../demos/multimedia/videoplayerdemo.cpp) |

| [14-acquisition 综合数据采集上位机](14-acquisition.md) | 综合项目 | [h](../../demos/projects/acquisitiondemo.h) / [cpp](../../demos/projects/acquisitiondemo.cpp) |


[共享辅助代码完整说明](common.md) · [运行、数据目录和验证边界](verification.md)
