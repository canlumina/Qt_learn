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
