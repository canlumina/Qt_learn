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
