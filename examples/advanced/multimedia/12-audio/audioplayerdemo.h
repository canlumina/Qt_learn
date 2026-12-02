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
