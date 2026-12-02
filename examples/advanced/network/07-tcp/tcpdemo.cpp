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
