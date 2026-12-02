# 07-tcp TCP 通信助手与 JSON 行协议

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

同时观察本机服务端和客户端，理解 TCP 字节流、消息重组和异步连接状态。

使用的 Qt 模块为 Network / Widgets

常用 API 包括 QTcpServer、QTcpSocket、readyRead、stateChanged、QTimer、QJsonDocument。

## 数据流

监听本机临时端口 → 客户端连接 → UTF-8 JSON 加换行 → 服务端缓冲重组 → 回显 → 客户端解析。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/network/07-tcp -B build/advanced/07-tcp/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/07-tcp/build
./build/advanced/07-tcp/build/tcpdemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/network/07-tcp/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![TCP 通信助手与 JSON 行协议启动界面](../images/07-tcp.png)

## 操作与检查

1. 启动本机服务端，端口 0 会自动分配并回填。
2. 点击连接后发送 JSON，对比服务端收到和客户端回显。
3. 点击分段发送，确认服务端收到的是完整对象。
4. 断开再连接，停止服务端，或填写未监听端口，观察恢复与错误提示。

## 限制与错误处理

服务端仅监听回环地址且只接收一个客户端；单帧 64 KiB；发送积压超过 128 KiB 时拒绝继续；连接超时 3 秒。不是通用服务器框架。

## 继续练习

- 一次发送两行，观察合帧处理。
- 增加长度头协议、消息类型和应用层确认。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/network/07-tcp/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(tcpdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(tcpdemo
    main.cpp
    tcpdemo.h
    tcpdemo.cpp
)
target_compile_features(tcpdemo PRIVATE cxx_std_17)
target_link_libraries(tcpdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)
```

### main.cpp

[打开文件](../../../examples/advanced/network/07-tcp/main.cpp)

```cpp
#include "tcpdemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动TCP 通信助手与 JSON 行协议，也可捕获实际启动界面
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

    TcpDemo window;
    window.setWindowTitle(QStringLiteral("TCP 通信助手与 JSON 行协议"));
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

### tcpdemo.h

[打开文件](../../../examples/advanced/network/07-tcp/tcpdemo.h)

```cpp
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
```

### tcpdemo.cpp

[打开文件](../../../examples/advanced/network/07-tcp/tcpdemo.cpp)

```cpp
#include "tcpdemo.h"
#include <QAbstractSocket>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QVBoxLayout>
#include <QJsonParseError>

bool JsonLineDecoder::feed(const QByteArray &bytes, QList<QJsonObject> *objects, QString *error)
{
    // 调用方每批最多读取 64 KiB，缓冲最多保留一个未完成帧。
    if (bytes.size() > 65536) {
        *error = QStringLiteral("单次输入超过 64 KiB。"); clear(); return false;
    }
    pending += bytes;
    int newline;
    while ((newline = pending.indexOf('\n')) >= 0) {
        if (newline > 65536) { *error = QStringLiteral("消息超过 64 KiB。"); clear(); return false; }
        const QByteArray line = pending.left(newline);
        pending.remove(0, newline + 1);
        QJsonParseError parse;
        const auto document = QJsonDocument::fromJson(line, &parse);
        if (parse.error != QJsonParseError::NoError || !document.isObject()) {
            *error = QStringLiteral("消息必须是每行一个 JSON 对象。"); clear(); return false;
        }
        objects->append(document.object());
    }
    if (pending.size() > 65536) { *error = QStringLiteral("未完成消息超过 64 KiB。"); clear(); return false; }
    return true;
}

void JsonLineDecoder::clear()
{
    pending.clear();
}

TcpDemo::TcpDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("07 TCP：先启动本机服务端，再连接、发送；分段发送用来观察消息重组。"), this));
    auto *form = new QFormLayout;
    host = new QLineEdit(QStringLiteral("127.0.0.1"), this);
    port = new QSpinBox(this);
    port->setRange(0, 65535);
    port->setSpecialValueText(tr("自动分配"));
    form->addRow(tr("客户端目标"), host);
    form->addRow(tr("端口"), port);
    layout->addLayout(form);
    auto *row = new QHBoxLayout;
    listenButton = new QPushButton(tr("启动本机服务端"), this);
    connectButton = new QPushButton(tr("连接"), this);
    sendButton = new QPushButton(tr("发送 JSON"), this);
    splitButton = new QPushButton(tr("分段发送"), this);
    for (auto *button : {listenButton, connectButton, sendButton, splitButton}) row->addWidget(button);
    layout->addLayout(row);
    message = new QLineEdit(QStringLiteral("{\"text\":\"你好，TCP\"}"), this);
    message->setMaxLength(16000);
    layout->addWidget(message);
    log = new QPlainTextEdit(this);
    log->setReadOnly(true);
    log->setMaximumBlockCount(300);
    layout->addWidget(log, 1);
    server = new QTcpServer(this);
    client = new QTcpSocket(this);
    client->setReadBufferSize(128 * 1024);
    connectTimer = new QTimer(this);
    connectTimer->setSingleShot(true);
    connectTimer->setInterval(3000);
    connect(connectTimer, &QTimer::timeout, this, [this] { log->appendPlainText(tr("连接超时。")); client->abort(); updateState(); });
    connect(listenButton, &QPushButton::clicked, this, [this] {
        if (server->isListening()) {
            server->close();
            if (peer) peer->abort();
            log->appendPlainText(tr("服务端已停止。"));
        } else if (server->listen(QHostAddress::LocalHost, quint16(port->value()))) {
            port->setValue(server->serverPort());
            log->appendPlainText(tr("仅监听本机，端口 %1。").arg(server->serverPort()));
        } else log->appendPlainText(server->errorString());
        updateState();
    });
    connect(connectButton, &QPushButton::clicked, this, [this] {
        if (client->state() != QAbstractSocket::UnconnectedState) { client->abort(); return; }
        if (port->value() == 0) { log->appendPlainText(tr("先启动服务端或填写目标端口。")); return; }
        clientDecoder.clear();
        client->connectToHost(host->text().trimmed(), quint16(port->value()));
        connectTimer->start();
        updateState();
    });
    connect(client, &QTcpSocket::connected, this, [this] { connectTimer->stop(); log->appendPlainText(tr("客户端已连接。")); updateState(); });
    connect(client, &QTcpSocket::disconnected, this, [this] {
        ++connectionEpoch; splitting = false;
        connectTimer->stop(); clientDecoder.clear(); log->appendPlainText(tr("客户端已断开。")); updateState();
    });
    connect(client, &QTcpSocket::stateChanged, this, [this] { updateState(); });
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(client, &QAbstractSocket::errorOccurred, this, [this] { connectTimer->stop(); log->appendPlainText(client->errorString()); });
#else
    connect(client, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this, [this] { connectTimer->stop(); log->appendPlainText(client->errorString()); });
#endif
    connect(client, &QTcpSocket::readyRead, this, [this] { receive(client, false); });
    // 示例仅接收一个客户端，额外连接立即释放，避免无界创建对象。
    connect(server, &QTcpServer::newConnection, this, [this] {
        while (server->hasPendingConnections()) {
            QTcpSocket *socket = server->nextPendingConnection();
            if (peer) { socket->abort(); socket->deleteLater(); continue; }
            peer = socket;
            socket->setReadBufferSize(128 * 1024);
            serverDecoder.clear();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { receive(socket, true); });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        }
    });
    connect(sendButton, &QPushButton::clicked, this, [this] { sendMessage(false); });
    connect(splitButton, &QPushButton::clicked, this, [this] { sendMessage(true); });
    updateState();
}

TcpDemo::~TcpDemo()
{
    for (auto *object : findChildren<QObject *>()) object->disconnect(this);
    connectTimer->stop(); client->abort();
    if (peer) peer->abort();
    server->close();
}

void TcpDemo::receive(QTcpSocket *socket, bool serverSide)
{
    QList<QJsonObject> messages;
    QString error;
    JsonLineDecoder &decoder = serverSide ? serverDecoder : clientDecoder;
    while (socket->bytesAvailable() > 0) {
        if (!decoder.feed(socket->read(65536), &messages, &error)) {
            log->appendPlainText(error); socket->abort(); return;
        }
    }
    for (const auto &object : messages) {
        const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
        log->appendPlainText((serverSide ? tr("服务端收到：") : tr("客户端收到回显：")) + QString::fromUtf8(bytes).trimmed());
        if (serverSide && (socket->bytesToWrite() > 128 * 1024 || socket->write(bytes) != bytes.size())) {
            log->appendPlainText(tr("回显发送失败或发送队列超过限制。")); socket->abort(); return;
        }
    }
}

void TcpDemo::sendMessage(bool split)
{
    if (splitting || client->state() != QAbstractSocket::ConnectedState) return;
    const QJsonDocument document = QJsonDocument::fromJson(message->text().toUtf8());
    if (!document.isObject()) { log->appendPlainText(tr("请输入 JSON 对象。")); return; }
    const QByteArray bytes = document.toJson(QJsonDocument::Compact) + '\n';
    if (client->bytesToWrite() > 128 * 1024) { log->appendPlainText(tr("发送队列已满，请稍后再试。")); return; }
    const int middle = split ? bytes.size() / 2 : bytes.size();
    if (client->write(bytes.left(middle)) != middle) { log->appendPlainText(client->errorString()); return; }
    if (split) {
        splitting = true;
        const quint64 epoch = connectionEpoch;
        sendButton->setEnabled(false);
        splitButton->setEnabled(false);
        // 定时回调绑定页面生命周期；分段期间不再接受其他发送。
        QTimer::singleShot(250, this, [this, bytes, middle, epoch] {
            if (epoch != connectionEpoch) return;
            if (client->state() == QAbstractSocket::ConnectedState
                && client->write(bytes.mid(middle)) != bytes.size() - middle)
                log->appendPlainText(client->errorString());
            splitting = false;
            updateState();
        });
    }
}

void TcpDemo::updateState()
{
    const bool connected = client->state() == QAbstractSocket::ConnectedState;
    const bool idle = client->state() == QAbstractSocket::UnconnectedState;
    listenButton->setText(server->isListening() ? tr("停止本机服务端") : tr("启动本机服务端"));
    connectButton->setText(idle ? tr("连接") : tr("断开 / 取消"));
    host->setEnabled(idle);
    port->setEnabled(idle && !server->isListening());
    sendButton->setEnabled(connected && !splitting);
    splitButton->setEnabled(connected && !splitting);
}
```

## Qt 官方文档

- [qtnetwork-programming](https://doc.qt.io/qt-6/qtnetwork-programming.html)
