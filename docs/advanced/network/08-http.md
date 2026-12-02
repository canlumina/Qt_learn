# 08-http 异步 HTTP JSON 客户端

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

无需外部服务即可练习 HTTP 请求、取消、超时、状态码和 JSON 错误。

使用的 Qt 模块为 Network / Widgets

常用 API 包括 QNetworkAccessManager、QNetworkReply、QNetworkRequest、QJsonParseError、QTimer。

## 数据流

用户 URL → QNetworkAccessManager GET → readyRead 有界累积 → finished 检查 HTTP 与网络状态 → JSON 格式化 → deleteLater。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/network/08-http -B build/advanced/08-http/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/08-http/build
./build/advanced/08-http/build/httpdemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/network/08-http/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![异步 HTTP JSON 客户端启动界面](../images/08-http.png)

## 操作与检查

1. 启动本机接口后点击 GET，观察格式化 JSON。
2. 把 /json 改为 /invalid，观察 JSON 解析失败。
3. 把路径改为 /error，观察 HTTP 500。
4. 请求不可达地址或响应缓慢接口，尝试取消并观察 5 秒超时。

## 限制与错误处理

一次只发一个 GET，响应最多 256 KiB、超时 5 秒；仅接受 HTTP(S)。内置接口仅用于学习，限制请求头 8 KiB，不是完整 HTTP 服务实现；HTTPS 仍依赖 TLS 后端。

## 继续练习

- 增加下载进度和流式写文件。
- 增加 Content-Type 检查和自定义业务字段校验。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/network/08-http/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(httpdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(httpdemo
    main.cpp
    httpdemo.h
    httpdemo.cpp
)
target_compile_features(httpdemo PRIVATE cxx_std_17)
target_link_libraries(httpdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)
```

### main.cpp

[打开文件](../../../examples/advanced/network/08-http/main.cpp)

```cpp
#include "httpdemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动异步 HTTP JSON 客户端，也可捕获实际启动界面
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

    HttpDemo window;
    window.setWindowTitle(QStringLiteral("异步 HTTP JSON 客户端"));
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

### httpdemo.h

[打开文件](../../../examples/advanced/network/08-http/httpdemo.h)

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

[打开文件](../../../examples/advanced/network/08-http/httpdemo.cpp)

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

## Qt 官方文档

- [qnetworkaccessmanager](https://doc.qt.io/qt-6/qnetworkaccessmanager.html)
