#ifndef LOGFILEDEMO_H
#define LOGFILEDEMO_H
#include <QWidget>
class QPlainTextEdit;
class QTimer;
class QLabel;
class QLineEdit;
/** @brief 按秒追加模拟日志，显示区和磁盘文件分别管理。 */
class LogFileDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建日志页面；parent 管理子对象；无返回值，不自动启动写入。 */
    explicit LogFileDemo(QWidget *parent = nullptr);
    /** @brief 向所选路径追加一条模拟日志；成功返回 true，失败暂停定时器并保留错误提示。 */
    bool appendSample();
private:
    QLineEdit *path;
    QPlainTextEdit *view;
    QTimer *timer;
    QLabel *status;
};
#endif
