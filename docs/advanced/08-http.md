# 08-http：异步 HTTP JSON 客户端

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

无需外部服务即可练习 HTTP 请求、取消、超时、状态码和 JSON 错误。

**Qt 模块**：Network / Widgets

**常用 API**：QNetworkAccessManager、QNetworkReply、QNetworkRequest、QJsonParseError、QTimer。

## 数据流

用户 URL → QNetworkAccessManager GET → readyRead 有界累积 → finished 检查 HTTP 与网络状态 → JSON 格式化 → deleteLater。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 08-http
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![异步 HTTP JSON 客户端 默认界面](images/08-http.png)

## 操作与检查

1. 启动本机接口后点击 GET，观察格式化 JSON。

2. 把 /json 改为 /invalid，观察 JSON 解析失败。

3. 把路径改为 /error，观察 HTTP 500。

4. 请求不可达地址或响应缓慢接口，尝试取消并观察 5 秒超时。


## 限制与错误处理

一次只发一个 GET，响应最多 256 KiB、超时 5 秒；仅接受 HTTP(S)。内置接口仅用于学习，限制请求头 8 KiB，不是完整 HTTP 服务实现；HTTPS 仍依赖 TLS 后端。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 增加下载进度和流式写文件。

- 增加 Content-Type 检查和自定义业务字段校验。


## 完整源码

### httpdemo.h

[打开源码](../../demos/network/httpdemo.h)

```cpp
#ifndef HTTPDEMO_H
#define HTTPDEMO_H
#include <QWidget>
#include <QPointer>
class QNetworkAccessManager;
class QNetworkReply;
class QTcpServer;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTimer;
/** @brief 自带本机测试接口的异步 HTTP JSON 客户端。 */
class HttpDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 初始化客户端及测试接口按钮；parent 管理对象；无返回值，不自动访问网络。 */
    explicit HttpDemo(QWidget *parent = nullptr);
    /** @brief 取消尚未完成的请求并断开页面回调；无参数、无返回值，避免退出期间访问控件。 */
    ~HttpDemo() override;
private:
    /** @brief 请求地址栏的 HTTP(S) URL；无参数、无返回值，限制 5 秒和 256 KiB 响应。 */
    void request();
    /** @brief 启动仅本机可访问的最小 HTTP 测试接口；无参数、无返回值。 */
    void startLocalServer();
    QNetworkAccessManager *manager;
    QPointer<QNetworkReply> reply;
    QTcpServer *server;
    QLineEdit *url;
    QPlainTextEdit *view;
    QPushButton *get;
    QPushButton *cancel;
    QTimer *timeout;
    QByteArray body;
    QString failure;
};
#endif
```

### httpdemo.cpp

[打开源码](../../demos/network/httpdemo.cpp)

```cpp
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
```


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qnetworkaccessmanager.html)
