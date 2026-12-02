#include "tcpdemo.h"

#include <QApplication>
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
    /** @brief 验证分段 JSON 重组及超长帧处理。 无参数、无返回值，使用隔离测试数据。 */
    void protocol();
    /** @brief 验证本机 TCP 分段发送与回显。 无参数、无返回值，使用隔离测试数据。 */
    void loopback();
};

void DemoCheck::protocol()
{
    JsonLineDecoder decoder; QList<QJsonObject> objects; QString error;
    QVERIFY(decoder.feed("{\"value\":", &objects, &error)); QVERIFY(objects.isEmpty());
    QVERIFY(decoder.feed("1}\n{\"value\":2}\n", &objects, &error)); QCOMPARE(objects.size(), 2);
    QCOMPARE(objects[0].value("value").toInt(), 1);
    QVERIFY(!decoder.feed("bad\n", &objects, &error));
    QVERIFY(decoder.feed(QByteArray(65536, 'x'), &objects, &error));
    QVERIFY(!decoder.feed("x", &objects, &error));
}

void DemoCheck::loopback()
{
    TcpDemo tcp; tcp.show();
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("启动本机服务端")) button->click();
    auto *server = tcp.findChild<QTcpServer *>(); QVERIFY(server && server->isListening());
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("连接")) button->click();
    auto *socket = tcp.findChild<QTcpSocket *>(); QVERIFY(socket);
    QTRY_COMPARE(socket->state(), QAbstractSocket::ConnectedState);
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("分段发送")) button->click();
    QTRY_VERIFY(tcp.findChild<QPlainTextEdit *>()->toPlainText().contains(QStringLiteral("客户端收到回显")));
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
#include "tcpdemo_check.moc"
