#include "httpdemo.h"

#include <QApplication>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证本机 HTTP 成功、错误、取消及超时。 无参数、无返回值，使用隔离测试数据。 */
    void loopback();
};

void DemoCheck::loopback()
{
    HttpDemo http;
    for (auto *button : http.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("启动本机接口")) button->click();
    auto *url = http.findChild<QLineEdit *>("httpUrl"); auto *view = http.findChild<QPlainTextEdit *>("httpResult");
    QPushButton *get = nullptr;
    for (auto *button : http.findChildren<QPushButton *>()) if (button->text() == "GET") get = button;
    QVERIFY(url && view && get); get->click();
    QTRY_VERIFY(get->isEnabled()); QVERIFY(view->toPlainText().contains("local-demo"));
    QString address = url->text(); address.replace("/json", "/invalid"); url->setText(address); get->click();
    QTRY_VERIFY(get->isEnabled()); QVERIFY(view->toPlainText().contains(QStringLiteral("JSON 解析失败")));
    address.replace("/invalid", "/error"); url->setText(address); get->click();
    QTRY_VERIFY(get->isEnabled()); QVERIFY(view->toPlainText().contains("500"));
    // 本机端口接受连接但不返回 HTTP，分别检查取消和定时器超时，避免依赖外网。
    QTcpServer silent;
    QVERIFY(silent.listen(QHostAddress::LocalHost, 0));
    url->setText(QStringLiteral("http://127.0.0.1:%1/").arg(silent.serverPort()));
    get->click();
    QTRY_VERIFY(silent.hasPendingConnections());
    auto *first = silent.nextPendingConnection(); QVERIFY(first);
    for (auto *button : http.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("取消")) button->click();
    QTRY_VERIFY(get->isEnabled()); QVERIFY(view->toPlainText().contains(QStringLiteral("取消")));
    first->abort(); first->deleteLater();
    get->click();
    QTRY_VERIFY_WITH_TIMEOUT(get->isEnabled(), 6500);
    QVERIFY(view->toPlainText().contains(QStringLiteral("超过 5 秒")));
}

/** @brief 启动 Qt Test；argc、argv 为测试参数，返回测试结果，使用临时数据目录。 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir temporary;
    if (!temporary.isValid())
        return 1;
    qputenv("LEARN_ADVANCED_DATA_DIR", temporary.path().toUtf8());
    DemoCheck checks;
    return QTest::qExec(&checks, argc, argv);
}
#include "httpdemo_check.moc"
