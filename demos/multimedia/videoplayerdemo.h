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
