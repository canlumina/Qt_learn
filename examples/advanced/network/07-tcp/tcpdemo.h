#ifndef TCPDEMO_H
#define TCPDEMO_H
#include <QWidget>
#include <QPointer>
class QTcpServer;
class QTcpSocket;
class QTimer;
class QLineEdit;
class QSpinBox;
class QPlainTextEdit;
class QPushButton;
#include <QByteArray>
#include <QJsonObject>
#include <QList>
/** @brief 每行一个 UTF-8 JSON 对象；处理 TCP 拆分和合并，并限制单帧 64 KiB。 */
class JsonLineDecoder {
public:
    /** @brief 追加 bytes 并返回完整对象到 objects；error 接收错误；成功返回 true，失败清空缓冲。 */
    bool feed(const QByteArray &bytes, QList<QJsonObject> *objects, QString *error);
    /** @brief 清空未完成帧；无参数、无返回值，断线或新连接前调用。 */
    void clear();
private:
    QByteArray pending;
};

/** @brief 本机 TCP 回显服务端和客户端，展示异步连接以及 JSON 行协议。 */
class TcpDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建通信页面；parent 管理对象；无返回值，不自动监听或连接。 */
    explicit TcpDemo(QWidget *parent = nullptr);
    /** @brief 先断开回调再终止连接，避免子对象析构信号访问已销毁的成员；无参数、无返回值。 */
    ~TcpDemo() override;
private:
    /** @brief 处理 socket 的有界读取；serverSide 选择解码器；无返回值，协议错误时断开。 */
    void receive(QTcpSocket *socket, bool serverSide);
    /** @brief 发送完整或分段的 JSON；split 为 true 时延迟发送第二半；无返回值。 */
    void sendMessage(bool split);
    /** @brief 按实际状态更新按钮和端口编辑权限；无参数、无返回值。 */
    void updateState();
    QTcpServer *server;
    QTcpSocket *client;
    QPointer<QTcpSocket> peer;
    QTimer *connectTimer;
    QLineEdit *host;
    QSpinBox *port;
    QLineEdit *message;
    QPlainTextEdit *log;
    QPushButton *listenButton;
    QPushButton *connectButton;
    QPushButton *sendButton;
    QPushButton *splitButton;
    JsonLineDecoder serverDecoder;
    JsonLineDecoder clientDecoder;
    bool splitting = false;
    quint64 connectionEpoch = 0;
};
#endif
