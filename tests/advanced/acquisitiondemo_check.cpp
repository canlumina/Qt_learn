#include "acquisitiondemo.h"

#include <QApplication>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <limits>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证模拟与 TCP 采集提交到本机 SQLite。 无参数、无返回值，使用隔离测试数据。 */
    void acquisition();
};

void DemoCheck::acquisition()
{
    AcquisitionDemo page;
    for (auto *button : page.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("开始采集")) button->click();
    QTest::qWait(450); QVERIFY(page.finish());
    SampleStore store; QString error;
    QVERIFY(store.open(qEnvironmentVariable("LEARN_ADVANCED_DATA_DIR") + "/acquisition.sqlite", &error));
    QList<SampleRecord> rows;
    QVERIFY(store.fetch(QString(), 0, std::numeric_limits<qint64>::max(), 50, 0, &rows, &error));
    QVERIFY(rows.size() >= 2);
    // 第二个页面使用同一独立数据库，检验不同 TCP 分段组合能进入同一条采集流水线。
    QTcpServer server; QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    AcquisitionDemo tcp;
    auto *source = tcp.findChild<QComboBox *>();
    auto *port = tcp.findChild<QSpinBox *>(); QVERIFY(source && port);
    source->setCurrentIndex(1); port->setValue(server.serverPort());
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("开始采集")) button->click();
    QTRY_VERIFY(server.hasPendingConnections());
    auto *client = server.nextPendingConnection(); QVERIFY(client);
    const QByteArray firstPart("{\"channel\":\"TCP-test\",\"value\":");
    QCOMPARE(client->write(firstPart), qint64(firstPart.size()));
    QTest::qWait(30);
    const QByteArray rest("12.5}\n{\"channel\":\"TCP-test\",\"value\":99}\n");
    QCOMPARE(client->write(rest), qint64(rest.size()));
    auto *model = tcp.findChild<QStandardItemModel *>(); QVERIFY(model);
    QTRY_COMPARE(model->rowCount(), 2);
    QVERIFY(tcp.finish());
    QVERIFY(store.fetch("TCP-test", 0, std::numeric_limits<qint64>::max(), 50, 0, &rows, &error));
    QCOMPARE(rows.size(), 2);
    QCOMPARE(rows[0].value + rows[1].value, 111.5);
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
#include "acquisitiondemo_check.moc"
