#ifndef UDPDEMO_H
#define UDPDEMO_H
#include <QWidget>
class QUdpSocket;
class QLineEdit;
class QPlainTextEdit;
class QLabel;
/** @brief 在两个本机 UDP 端点间收发有边界的数据报。 */
class UdpDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建两个 UDP socket；parent 管理对象；无返回值，绑定需用户点击。 */
    explicit UdpDemo(QWidget *parent = nullptr);
private:
    /** @brief 将 socket 的待收数据报逐个读出；无返回值，限制显示内容大小并检查返回值。 */
    void receive(QUdpSocket *socket);
    QUdpSocket *sender;
    QUdpSocket *receiver;
    QLineEdit *message;
    QPlainTextEdit *log;
    QLabel *status;
};
#endif
