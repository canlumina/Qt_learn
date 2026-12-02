# 09-udp 本机 UDP 数据报

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

观察 UDP 的消息边界，并与 TCP 的流式接收进行对照。

使用的 Qt 模块为 Network / Widgets

常用 API 包括 QUdpSocket、bind、hasPendingDatagrams、pendingDatagramSize、readDatagram。

## 数据流

两个本机 socket 绑定临时端口 → writeDatagram → readyRead 逐个读取 → 显示来源地址、端口和内容。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/network/09-udp -B build/advanced/09-udp/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/09-udp/build
./build/advanced/09-udp/build/udpdemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/network/09-udp/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![本机 UDP 数据报启动界面](../images/09-udp.png)

## 操作与检查

1. 点击绑定本机端点，记录两个自动分配的端口。
2. 输入中文或空文本发送，观察字节长度和内容。
3. 连续发送多次，确认每条是独立的数据报。
4. 重新绑定端点，确认仍能发送；与 TCP 分段实验比较。

## 限制与错误处理

仅本机单向发送，输入最多 1000 个字符，接收最多读取 4096 字节；不包含重传、排序、广播或设备发现。

## 继续练习

- 添加序号并检测丢包与乱序。
- 在可配置网卡和地址上练习设备发现。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/network/09-udp/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(udpdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(udpdemo
    main.cpp
    udpdemo.h
    udpdemo.cpp
)
target_compile_features(udpdemo PRIVATE cxx_std_17)
target_link_libraries(udpdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)
```

### main.cpp

[打开文件](../../../examples/advanced/network/09-udp/main.cpp)

```cpp
#include "udpdemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动本机 UDP 数据报，也可捕获实际启动界面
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

    UdpDemo window;
    window.setWindowTitle(QStringLiteral("本机 UDP 数据报"));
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

### udpdemo.h

[打开文件](../../../examples/advanced/network/09-udp/udpdemo.h)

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

[打开文件](../../../examples/advanced/network/09-udp/udpdemo.cpp)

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

## Qt 官方文档

- [qudpsocket](https://doc.qt.io/qt-6/qudpsocket.html)
