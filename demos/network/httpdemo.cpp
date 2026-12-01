#include "httpdemo.h"
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

HttpDemo::HttpDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("08 HTTP JSON：启动本机接口后发送请求；/invalid 测试坏 JSON，/error 测试 HTTP 500。"), this));
    url = new QLineEdit(this);
    url->setPlaceholderText(tr("http://主机:端口/json"));
    url->setObjectName("httpUrl");
    layout->addWidget(url);
    auto *row = new QHBoxLayout;
    auto *local = new QPushButton(tr("启动本机接口"), this);
    get = new QPushButton(tr("GET"), this);
    cancel = new QPushButton(tr("取消"), this);
    cancel->setEnabled(false);
    for (auto *button : {local, get, cancel}) row->addWidget(button);
    layout->addLayout(row);
    view = new QPlainTextEdit(this);
    view->setReadOnly(true);
    view->setMaximumBlockCount(500);
    view->setObjectName("httpResult");
    layout->addWidget(view, 1);
    manager = new QNetworkAccessManager(this);
    server = new QTcpServer(this);
    server->setMaxPendingConnections(4);
    timeout = new QTimer(this);
    timeout->setSingleShot(true);
    timeout->setInterval(5000);
    connect(local, &QPushButton::clicked, this, &HttpDemo::startLocalServer);
    connect(get, &QPushButton::clicked, this, &HttpDemo::request);
    connect(cancel, &QPushButton::clicked, this, [this] { if (reply) { failure = tr("用户取消请求。"); reply->abort(); } });
    connect(timeout, &QTimer::timeout, this, [this] { if (reply) { failure = tr("请求超过 5 秒。"); reply->abort(); } });
}

HttpDemo::~HttpDemo()
{
    timeout->stop();
    if (reply) { reply->disconnect(this); reply->abort(); }
    server->disconnect(this);
    server->close();
}

void HttpDemo::request()
{
    if (reply) return;
    const QUrl address = QUrl::fromUserInput(url->text());
    if (!address.isValid() || address.host().isEmpty()
        || (address.scheme() != "http" && address.scheme() != "https")) {
        view->setPlainText(tr("请输入有效的 HTTP 或 HTTPS 地址。")); return;
    }
    body.clear();
    failure.clear();
    reply = manager->get(QNetworkRequest(address));
    reply->setReadBufferSize(64 * 1024);
    get->setEnabled(false);
    cancel->setEnabled(true);
    timeout->start();
    // 边接收边限制容量，避免 finished 后一次性读入无界响应。
    connect(reply, &QNetworkReply::readyRead, this, [this] {
        body += reply->readAll();
        if (body.size() > 256 * 1024) { failure = tr("响应超过 256 KiB 限制。"); reply->abort(); }
    });
    connect(reply, &QNetworkReply::finished, this, [this] {
        timeout->stop();
        // abort 会关闭响应设备；取消或超时结束后不再读取已关闭的设备。
        if (reply->isOpen()) body += reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (body.size() > 256 * 1024 && failure.isEmpty()) failure = tr("响应超过大小限制。");
        if (!failure.isEmpty()) view->setPlainText(failure);
        else if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300)
            view->setPlainText(tr("请求失败，HTTP %1：%2").arg(status).arg(reply->errorString()));
        else {
            QJsonParseError error;
            const auto document = QJsonDocument::fromJson(body, &error);
            view->setPlainText(error.error == QJsonParseError::NoError
                ? QString::fromUtf8(document.toJson()) : tr("JSON 解析失败：%1").arg(error.errorString()));
        }
        reply->deleteLater();
        reply = nullptr;
        get->setEnabled(true);
        cancel->setEnabled(false);
    });
}

void HttpDemo::startLocalServer()
{
    if (!server->isListening()) {
        if (!server->listen(QHostAddress::LocalHost, 0)) { view->setPlainText(server->errorString()); return; }
        // 只为学习客户端提供固定响应，不作为通用 HTTP 服务器使用。
        connect(server, &QTcpServer::newConnection, this, [this] {
            while (server->hasPendingConnections()) {
                auto *socket = server->nextPendingConnection();
                socket->setReadBufferSize(8192);
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                QTimer::singleShot(3000, socket, [socket] { socket->abort(); socket->deleteLater(); });
                connect(socket, &QTcpSocket::readyRead, socket, [socket] {
                    QByteArray request = socket->property("request").toByteArray() + socket->readAll();
                    if (request.size() > 8192) { socket->abort(); return; }
                    if (!request.contains("\r\n\r\n")) { socket->setProperty("request", request); return; }
                    if (socket->property("responded").toBool()) return;
                    socket->setProperty("responded", true);
                    const QByteArray path = request.split(' ').value(1);
                    const QByteArray payload = path == "/invalid" ? QByteArray("invalid-json")
                        : QByteArray("{\"channel\":\"CH1\",\"value\":42.5,\"source\":\"local-demo\"}");
                    const QByteArray status = path == "/error" ? "500 Internal Server Error" : "200 OK";
                    const QByteArray response = "HTTP/1.1 " + status + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                        + QByteArray::number(payload.size()) + "\r\n\r\n" + payload;
                    if (socket->write(response) != response.size()) socket->abort(); else socket->disconnectFromHost();
                });
            }
        });
    }
    url->setText(QStringLiteral("http://127.0.0.1:%1/json").arg(server->serverPort()));
    view->setPlainText(tr("本机接口已启动。点击 GET，或将路径改为 /invalid、/error。"));
}
