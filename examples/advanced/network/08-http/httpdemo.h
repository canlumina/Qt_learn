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
