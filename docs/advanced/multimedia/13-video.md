# 13-video 本地视频播放器

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

用 QMediaPlayer 播放本地视频，通过 QVideoWidget 显示画面。

使用的 Qt 模块为 Multimedia / MultimediaWidgets / Widgets

常用 API 包括 QMediaPlayer::setVideoOutput、QVideoWidget、Qt::KeepAspectRatio。

## 数据流

选择本地视频 → QMediaPlayer 加载 → QVideoWidget 显示画面 → 进度、音量和状态更新。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/multimedia/13-video -B build/advanced/13-video/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/13-video/build
./build/advanced/13-video/build/videoplayerdemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/multimedia/13-video/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![本地视频播放器启动界面](../images/13-video.png)

## 操作与检查

1. 打开自己准备的小视频文件。
2. 播放、暂停、停止，并拖动进度。
3. 调整窗口尺寸，观察视频保持比例。
4. 测试不支持的格式和加载失败提示，再关闭窗口。

## 限制与错误处理

请准备一个本地小视频文件。解码和画面显示取决于系统的媒体后端和编解码器。

## 继续练习

- 加入全屏、截图和键盘快捷键。
- 研究视频帧处理与硬件解码能力，避免在 GUI 线程执行重计算。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/multimedia/13-video/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(videoplayerdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia MultimediaWidgets)

add_executable(videoplayerdemo
    main.cpp
    videoplayerdemo.h
    videoplayerdemo.cpp
)
target_compile_features(videoplayerdemo PRIVATE cxx_std_17)
target_link_libraries(videoplayerdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
    Qt${QT_VERSION_MAJOR}::MultimediaWidgets
)
```

### main.cpp

[打开文件](../../../examples/advanced/multimedia/13-video/main.cpp)

```cpp
#include "videoplayerdemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动本地视频播放器，也可捕获实际启动界面
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 0 表示正常退出或截图成功，1 表示截图失败
 * @note 先创建 QApplication，再于 GUI 线程创建窗口和截图。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("QtLearn"));
    app.setApplicationName(QStringLiteral("advanced_examples"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("将实际启动界面保存为 PNG"),
        QStringLiteral("file")});
    parser.process(app);
    const bool capture = parser.isSet(QStringLiteral("screenshot"));
    if (capture) {
        app.setStyle(QStringLiteral("Fusion"));
        app.setFont(QFont(QStringLiteral("Noto Sans CJK SC"), 10));
    }

    VideoPlayerDemo window;
    window.setWindowTitle(QStringLiteral("本地视频播放器"));
    window.resize(950, 740);
    window.show();

    if (capture) {
        const QString path = parser.value(QStringLiteral("screenshot"));
        QTimer::singleShot(700, &window, [&app, &window, path] {
            const bool saved = !path.isEmpty() && QDir().mkpath(QFileInfo(path).absolutePath())
                && window.grab().save(path, "PNG");
            app.exit(saved ? 0 : 1);
        });
    }
    return app.exec();
}
```

### videoplayerdemo.h

[打开文件](../../../examples/advanced/multimedia/13-video/videoplayerdemo.h)

```cpp
#ifndef VIDEOPLAYERDEMO_H
#define VIDEOPLAYERDEMO_H
#include <QWidget>
class QMediaPlayer;
class QSlider;
class QLabel;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
class QAudioOutput;
#endif
/** @brief 本地视频播放器，通过信号槽更新播放状态。 */
class VideoPlayerDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建播放器；parent 管理资源，无返回值，不自动播放。 */
    explicit VideoPlayerDemo(QWidget *parent = nullptr);
    /** @brief 断开状态回调并停止输出，防止子对象销毁时访问已释放控件；无参数、无返回值。 */
    ~VideoPlayerDemo() override;
    /** @brief 停止播放；无参数、无返回值，用于停止按钮和释放媒体。 */
    void stopPlayback();
private:
    /** @brief 选择本地媒体并加载；无参数、无返回值，选择取消时保持当前媒体。 */
    void openMedia();
    /** @brief 加载 path 对应的本地文件；无返回值，不启动播放，错误由播放器状态报告。 */
    void loadMedia(const QString &path);
    QMediaPlayer *player;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QAudioOutput *audio;
#endif
    QSlider *position;
    QLabel *status;
    QLabel *file;
};
#endif
```

### videoplayerdemo.cpp

[打开文件](../../../examples/advanced/multimedia/13-video/videoplayerdemo.cpp)

```cpp
#include "videoplayerdemo.h"
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaPlayer>
#include <QPushButton>
#include <QSlider>
#include <QUrl>
#include <QVBoxLayout>
#include <QVideoWidget>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#else
#include <QMediaContent>
#endif

VideoPlayerDemo::VideoPlayerDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("13 视频播放器：打开本地文件，观察媒体状态、进度和画面。"), this));
    auto *row = new QHBoxLayout;
    auto *open = new QPushButton(tr("打开媒体"), this);
    auto *play = new QPushButton(tr("播放"), this);
    auto *pause = new QPushButton(tr("暂停"), this);
    auto *stop = new QPushButton(tr("停止"), this);
    for (auto *button : {open, play, pause, stop}) row->addWidget(button);
    layout->addLayout(row);
    file = new QLabel(tr("尚未加载文件。"), this);
    file->setWordWrap(true); layout->addWidget(file);
    player = new QMediaPlayer(this);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    audio = new QAudioOutput(this);
    audio->setVolume(0.2);
    player->setAudioOutput(audio);
#else
    player->setVolume(20);
#endif
    auto *output = new QVideoWidget(this);
    output->setMinimumHeight(220);
    output->setAspectRatioMode(Qt::KeepAspectRatio);
    player->setVideoOutput(output);
    layout->addWidget(output, 1);
    position = new QSlider(Qt::Horizontal, this);
    position->setRange(0, 1000);
    layout->addWidget(new QLabel(tr("播放进度（拖动后释放跳转）"), this));
    layout->addWidget(position);
    auto *volume = new QSlider(Qt::Horizontal, this);
    volume->setRange(0, 100); volume->setValue(20);
    layout->addWidget(new QLabel(tr("音量"), this)); layout->addWidget(volume);
    status = new QLabel(tr("等待加载；实际播放需要可用的媒体后端、编解码器和音频设备。"), this);
    status->setWordWrap(true); layout->addWidget(status);
    connect(open, &QPushButton::clicked, this, &VideoPlayerDemo::openMedia);
    connect(play, &QPushButton::clicked, player, &QMediaPlayer::play);
    connect(pause, &QPushButton::clicked, player, &QMediaPlayer::pause);
    connect(stop, &QPushButton::clicked, this, &VideoPlayerDemo::stopPlayback);
    connect(volume, &QSlider::valueChanged, this, [this](int value) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        audio->setVolume(value / 100.0);
#else
        player->setVolume(value);
#endif
    });
    connect(position, &QSlider::sliderReleased, this, [this] {
        if (player->isSeekable()) player->setPosition(player->duration() * position->value() / 1000);
    });
    connect(player, &QMediaPlayer::positionChanged, this, [this](qint64 milliseconds) {
        if (!position->isSliderDown())
            position->setValue(player->duration() > 0 ? int(milliseconds * 1000 / player->duration()) : 0);
    });
    connect(player, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
        status->setText(tr("时长 %1 秒。").arg(duration / 1000.0, 0, 'f', 1));
    });
    connect(player, &QMediaPlayer::seekableChanged, position, &QSlider::setEnabled);
    connect(player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus state) {
        if (state == QMediaPlayer::InvalidMedia) status->setText(tr("媒体无效：%1").arg(player->errorString()));
        else if (state == QMediaPlayer::EndOfMedia) status->setText(tr("播放结束。"));
    });
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &message) { status->setText(message); });
    connect(player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState state) { status->setText(tr("播放状态：%1（0 停止 / 1 播放 / 2 暂停）").arg(int(state))); });
#else
    connect(player, QOverload<QMediaPlayer::Error>::of(&QMediaPlayer::error), this, [this] { status->setText(player->errorString()); });
    connect(player, &QMediaPlayer::stateChanged, this, [this](QMediaPlayer::State state) { status->setText(tr("播放状态：%1（0 停止 / 1 播放 / 2 暂停）").arg(int(state))); });
#endif
}

VideoPlayerDemo::~VideoPlayerDemo()
{
    player->disconnect(this);
    player->stop();
}

void VideoPlayerDemo::openMedia()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("打开本地媒体"));
    if (!path.isEmpty()) loadMedia(path);
}

void VideoPlayerDemo::loadMedia(const QString &path)
{
    if (!QFileInfo(path).isFile()) { status->setText(tr("文件不存在。")); return; }
    player->stop();
    file->setText(path);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    player->setSource(QUrl::fromLocalFile(path));
#else
    player->setMedia(QMediaContent(QUrl::fromLocalFile(path)));
#endif
    status->setText(tr("已请求加载；点击播放。"));
}

void VideoPlayerDemo::stopPlayback()
{
    player->stop();
}
```

## Qt 官方文档

- [qvideowidget](https://doc.qt.io/qt-6/qvideowidget.html)
