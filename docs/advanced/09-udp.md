# 09-udp：本机 UDP 数据报

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

观察 UDP 的消息边界，并与 TCP 的流式接收进行对照。

**Qt 模块**：Network / Widgets

**常用 API**：QUdpSocket、bind、hasPendingDatagrams、pendingDatagramSize、readDatagram。

## 数据流

两个本机 socket 绑定临时端口 → writeDatagram → readyRead 逐个读取 → 显示来源地址、端口和内容。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 09-udp
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![本机 UDP 数据报 默认界面](images/09-udp.png)

## 操作与检查

1. 点击绑定本机端点，记录两个自动分配的端口。

2. 输入中文或空文本发送，观察字节长度和内容。

3. 连续发送多次，确认每条是独立的数据报。

4. 重新绑定端点，确认仍能发送；与 TCP 分段实验比较。


## 限制与错误处理

仅本机单向发送，输入最多 1000 个字符，接收最多读取 4096 字节；不包含重传、排序、广播或设备发现。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 添加序号并检测丢包与乱序。

- 在可配置网卡和地址上练习设备发现。


## 完整源码

### udpdemo.h

[打开源码](../../demos/network/udpdemo.h)

```cpp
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
```

### udpdemo.cpp

[打开源码](../../demos/network/udpdemo.cpp)

```cpp
#include "udpdemo.h"
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUdpSocket>
#include <QVBoxLayout>

UdpDemo::UdpDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("09 UDP：绑定两个本机端点，发送一条就是一个数据报；不保证交付与顺序。"), this));
    auto *row = new QHBoxLayout;
    auto *bind = new QPushButton(tr("绑定本机端点"), this);
    auto *send = new QPushButton(tr("发送数据报"), this);
    send->setEnabled(false);
    row->addWidget(bind);
    row->addWidget(send);
    layout->addLayout(row);
    message = new QLineEdit(tr("你好，UDP"), this);
    message->setMaxLength(1000);
    status = new QLabel(tr("尚未绑定。"), this);
    log = new QPlainTextEdit(this);
    log->setReadOnly(true);
    log->setMaximumBlockCount(300);
    layout->addWidget(message);
    layout->addWidget(status);
    layout->addWidget(log, 1);
    sender = new QUdpSocket(this);
    receiver = new QUdpSocket(this);
    connect(bind, &QPushButton::clicked, this, [this, send] {
        sender->close(); receiver->close();
        const bool ok = sender->bind(QHostAddress(QHostAddress::LocalHost), quint16(0))
            && receiver->bind(QHostAddress(QHostAddress::LocalHost), quint16(0));
        send->setEnabled(ok);
        if (!ok) { status->setText(tr("绑定失败：%1 / %2").arg(sender->errorString(), receiver->errorString())); sender->close(); receiver->close(); }
        else status->setText(tr("发送端 %1 → 接收端 %2").arg(sender->localPort()).arg(receiver->localPort()));
    });
    connect(send, &QPushButton::clicked, this, [this] {
        const QByteArray bytes = message->text().toUtf8();
        if (sender->writeDatagram(bytes, QHostAddress::LocalHost, receiver->localPort()) != bytes.size())
            status->setText(tr("发送失败：%1").arg(sender->errorString()));
    });
    connect(receiver, &QUdpSocket::readyRead, this, [this] { receive(receiver); });
}

void UdpDemo::receive(QUdpSocket *socket)
{
    while (socket->hasPendingDatagrams()) {
        QByteArray bytes;
        bytes.resize(int(qMin<qint64>(socket->pendingDatagramSize(), 4096)));
        QHostAddress address;
        quint16 port = 0;
        const qint64 read = socket->readDatagram(bytes.data(), bytes.size(), &address, &port);
        if (read < 0) { status->setText(socket->errorString()); return; }
        bytes.resize(int(read));
        log->appendPlainText(tr("来自 %1:%2，%3 字节：%4").arg(address.toString()).arg(port).arg(read).arg(QString::fromUtf8(bytes)));
    }
}
```


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qudpsocket.html)
