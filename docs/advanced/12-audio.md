# 12-audio：本地音频播放器

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

学习媒体状态、播放控制、音量和进度；Qt 5/6 的接口差异集中封装。

**Qt 模块**：Multimedia / MultimediaWidgets / Widgets

**常用 API**：QMediaPlayer；Qt 6 QAudioOutput；Qt 5 setMedia / setVolume；位置、时长、错误和播放状态信号。

## 数据流

选择文件或生成测试 WAV → 加载媒体 → 用户点击播放 → 状态和位置通知界面 → 拖动释放后 seek。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 12-audio
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![本地音频播放器 默认界面](images/12-audio.png)

## 操作与检查

1. 点击生成测试 WAV，生成一秒 440 Hz PCM；程序只加载，不自动播放。

2. 确认系统音量后点击播放，测试暂停和停止。

3. 打开自己的较长音频，测试音量与拖动进度。

4. 打开不支持的文件观察错误；切换到其他项目应停止播放。


## 限制与错误处理

编译和页面创建不代表播放成功；依赖真实音频设备、Qt 媒体后端及编解码器。没有录音、播放列表或网络流。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 增加播放列表、循环模式和时长格式化。

- 了解设备枚举后添加音频输出设备选择。


## 完整源码

### audioplayerdemo.h

[打开源码](../../demos/multimedia/audioplayerdemo.h)

```cpp
#ifndef AUDIOPLAYERDEMO_H
#define AUDIOPLAYERDEMO_H
#include <QWidget>
class QMediaPlayer;
class QSlider;
class QLabel;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
class QAudioOutput;
#endif
/** @brief 音频与视频页共用的播放控制；媒体版本差异集中在此处理。 */
class MediaPanel : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建播放器；video 为 true 时创建视频区域；parent 管理资源，无返回值，不自动播放。 */
    explicit MediaPanel(bool video, QWidget *parent = nullptr);
    /** @brief 断开状态回调并停止输出，防止子对象销毁时访问已释放控件；无参数、无返回值。 */
    ~MediaPanel() override;
    /** @brief 停止播放；无参数、无返回值，用于切换页面和关闭程序。 */
    void stopPlayback();
private:
    /** @brief 选择本地媒体并加载；无参数、无返回值，选择取消时保持当前媒体。 */
    void openMedia();
    /** @brief 生成 1 秒低音量 WAV 测试文件；无参数、无返回值，只加载不自动播放。 */
    void createWave();
    /** @brief 加载 path 对应的本地文件；无返回值，不启动播放，错误由播放器状态报告。 */
    void loadMedia(const QString &path);
    QMediaPlayer *player;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QAudioOutput *audio;
#endif
    QSlider *position;
    QLabel *status;
    QLabel *file;
    bool video;
};
/** @brief 本地音频播放器练习。 */
class AudioPlayerDemo : public MediaPanel {
public:
    /** @brief 创建音频页；parent 管理对象；无返回值，不自动播放或创建文件。 */
    explicit AudioPlayerDemo(QWidget *parent = nullptr);
};
#endif
```

### audioplayerdemo.cpp

[打开源码](../../demos/multimedia/audioplayerdemo.cpp)

```cpp
#include "audioplayerdemo.h"
#include "common/demohelpers.h"
#include <QDataStream>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaPlayer>
#include <QPushButton>
#include <QSaveFile>
#include <QSlider>
#include <QUrl>
#include <QVBoxLayout>
#include <QVideoWidget>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#else
#include <QMediaContent>
#endif
#include <cmath>

MediaPanel::MediaPanel(bool showVideo, QWidget *parent) : QWidget(parent), video(showVideo)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(video ? tr("13 视频播放器：打开本地文件，观察媒体状态、进度和画面。")
        : tr("12 音频播放器：可生成 WAV 测试文件；点击播放才会输出声音。"), this));
    auto *row = new QHBoxLayout;
    auto *open = new QPushButton(tr("打开媒体"), this);
    auto *play = new QPushButton(tr("播放"), this);
    auto *pause = new QPushButton(tr("暂停"), this);
    auto *stop = new QPushButton(tr("停止"), this);
    for (auto *button : {open, play, pause, stop}) row->addWidget(button);
    if (!video) {
        auto *wave = new QPushButton(tr("生成测试 WAV"), this);
        row->addWidget(wave);
        connect(wave, &QPushButton::clicked, this, &MediaPanel::createWave);
    }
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
    if (video) {
        auto *output = new QVideoWidget(this);
        output->setMinimumHeight(220);
        output->setAspectRatioMode(Qt::KeepAspectRatio);
        player->setVideoOutput(output);
        layout->addWidget(output, 1);
    }
    position = new QSlider(Qt::Horizontal, this);
    position->setRange(0, 1000);
    layout->addWidget(new QLabel(tr("播放进度（拖动后释放跳转）"), this));
    layout->addWidget(position);
    auto *volume = new QSlider(Qt::Horizontal, this);
    volume->setRange(0, 100); volume->setValue(20);
    layout->addWidget(new QLabel(tr("音量"), this)); layout->addWidget(volume);
    status = new QLabel(tr("等待加载；实际播放需要可用的媒体后端、编解码器和音频设备。"), this);
    status->setWordWrap(true); layout->addWidget(status);
    if (!video) layout->addStretch();
    connect(open, &QPushButton::clicked, this, &MediaPanel::openMedia);
    connect(play, &QPushButton::clicked, player, &QMediaPlayer::play);
    connect(pause, &QPushButton::clicked, player, &QMediaPlayer::pause);
    connect(stop, &QPushButton::clicked, this, &MediaPanel::stopPlayback);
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

MediaPanel::~MediaPanel()
{
    player->disconnect(this);
    player->stop();
}

void MediaPanel::openMedia()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("打开本地媒体"));
    if (!path.isEmpty()) loadMedia(path);
}

void MediaPanel::loadMedia(const QString &path)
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

void MediaPanel::stopPlayback()
{
    player->stop();
}

void MediaPanel::createWave()
{
    const QString path = DemoHelpers::dataPath("test-tone.wav");
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) { status->setText(output.errorString()); return; }
    // PCM：单声道、16 位、22050 Hz，一秒 440 Hz 正弦；写入标准小端 WAV 头。
    QDataStream stream(&output);
    stream.setByteOrder(QDataStream::LittleEndian);
    const int rate = 22050;
    stream.writeRawData("RIFF", 4); stream << quint32(36 + rate * 2);
    stream.writeRawData("WAVEfmt ", 8); stream << quint32(16) << quint16(1) << quint16(1)
        << quint32(rate) << quint32(rate * 2) << quint16(2) << quint16(16);
    stream.writeRawData("data", 4); stream << quint32(rate * 2);
    for (int i = 0; i < rate; ++i) stream << qint16(std::sin(2 * 3.141592653589793 * 440 * i / rate) * 2500);
    if (stream.status() != QDataStream::Ok || !output.commit()) { status->setText(tr("WAV 写入失败。")); return; }
    loadMedia(path);
}

AudioPlayerDemo::AudioPlayerDemo(QWidget *parent) : MediaPanel(false, parent) {}
```

## 本项目复用的代码

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qmediaplayer.html)
