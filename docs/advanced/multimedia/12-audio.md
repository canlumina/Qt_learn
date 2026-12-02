# 12-audio 本地音频播放器

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

学习媒体状态、播放控制、音量和进度；Qt 5/6 的接口差异集中封装。

使用的 Qt 模块为 Multimedia / Widgets

常用 API 包括 QMediaPlayer；Qt 6 QAudioOutput；Qt 5 setMedia / setVolume；位置、时长、错误和播放状态信号。

## 数据流

选择文件或生成测试 WAV → 加载媒体 → 用户点击播放 → 状态和位置通知界面 → 拖动释放后 seek。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/multimedia/12-audio -B build/advanced/12-audio/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/12-audio/build
./build/advanced/12-audio/build/audioplayerdemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/multimedia/12-audio/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![本地音频播放器启动界面](../images/12-audio.png)

## 操作与检查

1. 点击生成测试 WAV，生成一秒 440 Hz PCM；程序只加载，不自动播放。
2. 确认系统音量后点击播放，测试暂停和停止。
3. 打开自己的较长音频，测试音量与拖动进度。
4. 打开不支持的文件观察错误，关闭窗口结束播放。

## 限制与错误处理

编译和页面创建不代表播放成功；依赖真实音频设备、Qt 媒体后端及编解码器。没有录音、播放列表或网络流。

## 继续练习

- 增加播放列表、循环模式和时长格式化。
- 了解设备枚举后添加音频输出设备选择。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/multimedia/12-audio/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(audioplayerdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia)

add_executable(audioplayerdemo
    main.cpp
    audioplayerdemo.h
    audioplayerdemo.cpp
)
target_compile_features(audioplayerdemo PRIVATE cxx_std_17)
target_link_libraries(audioplayerdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
)
```

### main.cpp

[打开文件](../../../examples/advanced/multimedia/12-audio/main.cpp)

```cpp
#include "audioplayerdemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动本地音频播放器，也可捕获实际启动界面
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

    AudioPlayerDemo window;
    window.setWindowTitle(QStringLiteral("本地音频播放器"));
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

### audioplayerdemo.h

[打开文件](../../../examples/advanced/multimedia/12-audio/audioplayerdemo.h)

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
/** @brief 本地音频播放器，通过信号槽更新播放状态。 */
class AudioPlayerDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建播放器；parent 管理资源，无返回值，不自动播放。 */
    explicit AudioPlayerDemo(QWidget *parent = nullptr);
    /** @brief 断开状态回调并停止输出，防止子对象销毁时访问已释放控件；无参数、无返回值。 */
    ~AudioPlayerDemo() override;
    /** @brief 停止播放；无参数、无返回值，用于停止按钮和释放媒体。 */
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
};
#endif
```

### audioplayerdemo.cpp

[打开文件](../../../examples/advanced/multimedia/12-audio/audioplayerdemo.cpp)

```cpp
#include "audioplayerdemo.h"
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
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#else
#include <QMediaContent>
#endif
#include <cmath>
#include <QDir>
#include <QStandardPaths>

namespace {
/** @brief 获取学习数据路径并创建父目录；name 为文件名；返回绝对路径，失败返回空串；仅在 GUI 线程调用。 */
QString dataPath(const QString &name)
{
    // 测试和截图通过环境变量隔离数据，正常运行写入应用数据目录。
    QString directory = qEnvironmentVariable("LEARN_ADVANCED_DATA_DIR");
    if (directory.isEmpty())
        directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return QString();
    return QDir(directory).absoluteFilePath(name);
}
}


AudioPlayerDemo::AudioPlayerDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("12 音频播放器：可生成 WAV 测试文件；点击播放才会输出声音。"), this));
    auto *row = new QHBoxLayout;
    auto *open = new QPushButton(tr("打开媒体"), this);
    auto *play = new QPushButton(tr("播放"), this);
    auto *pause = new QPushButton(tr("暂停"), this);
    auto *stop = new QPushButton(tr("停止"), this);
    for (auto *button : {open, play, pause, stop}) row->addWidget(button);
    auto *wave = new QPushButton(tr("生成测试 WAV"), this);
    row->addWidget(wave);
    connect(wave, &QPushButton::clicked, this, &AudioPlayerDemo::createWave);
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
    position = new QSlider(Qt::Horizontal, this);
    position->setRange(0, 1000);
    layout->addWidget(new QLabel(tr("播放进度（拖动后释放跳转）"), this));
    layout->addWidget(position);
    auto *volume = new QSlider(Qt::Horizontal, this);
    volume->setRange(0, 100); volume->setValue(20);
    layout->addWidget(new QLabel(tr("音量"), this)); layout->addWidget(volume);
    status = new QLabel(tr("等待加载；实际播放需要可用的媒体后端、编解码器和音频设备。"), this);
    status->setWordWrap(true); layout->addWidget(status);
    layout->addStretch();
    connect(open, &QPushButton::clicked, this, &AudioPlayerDemo::openMedia);
    connect(play, &QPushButton::clicked, player, &QMediaPlayer::play);
    connect(pause, &QPushButton::clicked, player, &QMediaPlayer::pause);
    connect(stop, &QPushButton::clicked, this, &AudioPlayerDemo::stopPlayback);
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

AudioPlayerDemo::~AudioPlayerDemo()
{
    player->disconnect(this);
    player->stop();
}

void AudioPlayerDemo::openMedia()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("打开本地媒体"));
    if (!path.isEmpty()) loadMedia(path);
}

void AudioPlayerDemo::loadMedia(const QString &path)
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

void AudioPlayerDemo::stopPlayback()
{
    player->stop();
}

void AudioPlayerDemo::createWave()
{
    const QString path = dataPath("test-tone.wav");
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
```

## Qt 官方文档

- [qmediaplayer](https://doc.qt.io/qt-6/qmediaplayer.html)
