# 13-video：本地视频播放器

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

复用音频控制并将视频输出到 QWidget 界面。

**Qt 模块**：Multimedia / MultimediaWidgets / Widgets

**常用 API**：QMediaPlayer::setVideoOutput、QVideoWidget、Qt::KeepAspectRatio。

## 数据流

选择本地视频 → QMediaPlayer 加载 → QVideoWidget 显示视频 → 共用进度、音量和状态。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 13-video
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![本地视频播放器 默认界面](images/13-video.png)

## 操作与检查

1. 打开自己准备的小视频文件。

2. 播放、暂停、停止，并拖动进度。

3. 调整窗口尺寸，观察视频保持比例。

4. 切换页面确认停止；测试不支持的格式和文件加载失败提示。


## 限制与错误处理

需自己准备可用的视频文件，仓库不附带第三方媒体。真实解码和画面需桌面及目标设备验证；视频页复用音频页的 MediaPanel。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 加入全屏、截图和键盘快捷键。

- 研究视频帧处理与硬件解码能力，避免在 GUI 线程执行重计算。


## 完整源码

### videoplayerdemo.h

[打开源码](../../demos/multimedia/videoplayerdemo.h)

```cpp
#ifndef VIDEOPLAYERDEMO_H
#define VIDEOPLAYERDEMO_H
#include "audioplayerdemo.h"
/** @brief 复用音频控制并增加 QVideoWidget 的视频页面。 */
class VideoPlayerDemo : public MediaPanel {
public:
    /** @brief 创建视频页面；parent 管理控件；无返回值，不自动加载或播放文件。 */
    explicit VideoPlayerDemo(QWidget *parent = nullptr);
};
#endif
```

### videoplayerdemo.cpp

[打开源码](../../demos/multimedia/videoplayerdemo.cpp)

```cpp
#include "videoplayerdemo.h"

VideoPlayerDemo::VideoPlayerDemo(QWidget *parent) : MediaPanel(true, parent) {}
```

## 本项目复用的代码

- [demos/multimedia/audioplayerdemo.h](../../demos/multimedia/audioplayerdemo.h)

- [demos/multimedia/audioplayerdemo.cpp](../../demos/multimedia/audioplayerdemo.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qvideowidget.html)
