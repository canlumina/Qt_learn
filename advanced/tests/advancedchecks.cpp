#include "advancedwindow.h"
#include "common/demohelpers.h"
#include "demos/io/textfiledemo.h"
#include "demos/io/configdemo.h"
#include "demos/io/logfiledemo.h"
#include "demos/data/sampletabledemo.h"
#include "demos/painting/livecurvedemo.h"
#ifdef ADVANCED_NETWORK
#include "common/lineprotocol.h"
#include "demos/network/httpdemo.h"
#include "demos/network/tcpdemo.h"
#include "demos/network/udpdemo.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#endif
#ifdef ADVANCED_DATABASE
#include "common/samplestore.h"
#endif
#ifdef ADVANCED_PROJECTS
#include "demos/projects/acquisitiondemo.h"
#endif
#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocument>
#include <QTimer>
#include <QComboBox>
#include <QSpinBox>
#include <limits>

/** @brief 进阶关键边界回归：文件保留、协议重组、事务回滚和页面构建。 */
class AdvancedChecks : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证中文保存、错误 UTF-8 和失败时保留编辑状态；无参数、无返回值，使用临时目录。 */
    void textFiles();
    /** @brief 验证配置整体拒绝及恢复、日志追加和 CSV 引用；无参数、无返回值，使用隔离文件。 */
    void configAndCsv();
    /** @brief 验证数值排序后删除映射和曲线容量；无参数、无返回值，仅 GUI 线程。 */
    void modelsAndCurve();
    /** @brief 创建所有已构建的页面并完成一次绘制；无参数、无返回值，不自动播放。 */
    void allPages();
#ifdef ADVANCED_NETWORK
    /** @brief 验证拆帧、合帧、超长帧以及无效 JSON；无参数、无返回值。 */
    void protocol();
    /** @brief 在本机验证实际 TCP 回显、HTTP 成功/失败和 UDP 收发；无参数、无返回值。 */
    void localNetwork();
#endif
#ifdef ADVANCED_DATABASE
    /** @brief 验证参数绑定、跨连接持久化和整批回滚；无参数、无返回值，使用临时 SQLite。 */
    void sqliteTransactions();
#endif
#ifdef ADVANCED_PROJECTS
    /** @brief 验证模拟及分段 TCP 采样落库；无参数、无返回值，使用本机临时服务和隔离数据库。 */
    void acquisition();
#endif
};

void AdvancedChecks::textFiles()
{
    QTemporaryDir directory; QVERIFY(directory.isValid());
    const QString path = directory.filePath("text.txt");
    TextFileDemo page;
    auto *editor = page.findChild<QPlainTextEdit *>("textEditor"); QVERIFY(editor);
    editor->setPlainText(QStringLiteral("中文第一行\n第二行 🌱")); editor->document()->setModified(true);
    QVERIFY(page.saveFile(path)); QVERIFY(!editor->document()->isModified());
    QString text, error; QVERIFY(DemoHelpers::readUtf8(path, &text, &error)); QCOMPARE(text, editor->toPlainText());
    editor->appendPlainText(QStringLiteral("新内容")); const QString unsaved = editor->toPlainText();
    QVERIFY(!page.saveFile(directory.filePath("missing/text.txt"))); QVERIFY(editor->document()->isModified());
    QVERIFY(!page.loadFile(directory.filePath("missing.txt"))); QCOMPARE(editor->toPlainText(), unsaved);
    QFile invalid(directory.filePath("invalid.txt")); QVERIFY(invalid.open(QIODevice::WriteOnly));
    QCOMPARE(invalid.write(QByteArray::fromHex("fffe")), qint64(2)); invalid.close();
    QVERIFY(!page.loadFile(invalid.fileName())); QCOMPARE(editor->toPlainText(), unsaved);
    QVERIFY(invalid.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(invalid.write(QByteArray::fromHex("e4b8")), qint64(2)); invalid.close();
    QVERIFY(!page.loadFile(invalid.fileName())); QCOMPARE(editor->toPlainText(), unsaved);
    QVERIFY(!page.loadFile(directory.path())); QCOMPARE(editor->toPlainText(), unsaved);
    QVERIFY(!DemoHelpers::readUtf8(path, &text, &error, 1));
}

void AdvancedChecks::configAndCsv()
{
    ConfigDemo page;
    QString error; const auto before = page.configuration();
    QVERIFY(!page.applyJson(QJsonObject{{"name", "valid"}, {"intervalMs", 1.5}}, &error));
    QCOMPARE(page.configuration(), before);
    QVERIFY(!page.applyJson(QJsonObject{{"name", 12}}, &error));
    QVERIFY(page.applyJson(QJsonObject{}, &error));
    const QJsonObject custom{{"name", QStringLiteral("采集站 A")}, {"intervalMs", 250}};
    QVERIFY(page.applyJson(custom, &error));
    QVERIFY(page.saveSettings());
    ConfigDemo reopened;
    QCOMPARE(reopened.configuration(), custom);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    LogFileDemo log;
    auto *logPath = log.findChild<QLineEdit *>("logPath"); QVERIFY(logPath);
    logPath->setText(directory.filePath("samples.log"));
    QVERIFY(log.appendSample()); QVERIFY(log.appendSample());
    QString contents;
    QVERIFY(DemoHelpers::readUtf8(logPath->text(), &contents, &error));
    QCOMPARE(contents.count(QStringLiteral("模拟采样正常")), 2);
    logPath->setText(directory.filePath("missing/samples.log"));
    QVERIFY(!log.appendSample());
    QStandardItemModel model(1, 1); model.setHeaderData(0, Qt::Horizontal, "name");
    model.setData(model.index(0, 0), QStringLiteral("a,\"b\"\nc"));
    QVERIFY(DemoHelpers::exportCsv(directory.filePath("table.csv"), &model, &error));
    QString csv; QVERIFY(DemoHelpers::readUtf8(directory.filePath("table.csv"), &csv, &error));
    QCOMPARE(csv, QStringLiteral("\"name\"\n\"a,\"\"b\"\"\nc\"\n"));
}

void AdvancedChecks::modelsAndCurve()
{
    CurveCanvas curve;
    for (int i = 0; i < 400; ++i) curve.appendValue(i % 100);
    QCOMPARE(curve.pointCount(), 300); curve.clearValues(); QCOMPARE(curve.pointCount(), 0);
    SampleTableDemo page;
    auto *table = page.findChild<QTableView *>("samplesTable"); QVERIFY(table);
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(table->model()); QVERIFY(proxy);
    auto *model = qobject_cast<QStandardItemModel *>(proxy->sourceModel()); QVERIFY(model);
    proxy->sort(2, Qt::DescendingOrder);
    proxy->setFilterFixedString("CH2");
    const auto source = proxy->mapToSource(proxy->index(0, 0));
    const int row = source.row(); const int count = model->rowCount();
    QVERIFY(row >= 0);
    const double removedValue = model->index(row, 2).data().toDouble();
    table->setCurrentIndex(proxy->index(0, 0)); page.removeSelected();
    QCOMPARE(model->rowCount(), count - 1);
    for (int index = 0; index < model->rowCount(); ++index)
        QVERIFY(model->index(index, 2).data().toDouble() != removedValue);
}

void AdvancedChecks::allPages()
{
    AdvancedWindow window; window.show();
    QVERIFY(window.projectIds().size() >= 6);
    for (const auto &id : window.projectIds()) {
        QWidget *page = window.openProject(id); QVERIFY2(page, qPrintable(id));
        QCoreApplication::processEvents(); QVERIFY(!page->grab().isNull());
    }
    QVERIFY(!window.openProject("missing-project"));
}

#ifdef ADVANCED_NETWORK
void AdvancedChecks::protocol()
{
    JsonLineDecoder decoder; QList<QJsonObject> objects; QString error;
    QVERIFY(decoder.feed("{\"value\":", &objects, &error)); QVERIFY(objects.isEmpty());
    QVERIFY(decoder.feed("1}\n{\"value\":2}\n", &objects, &error)); QCOMPARE(objects.size(), 2);
    QCOMPARE(objects[0].value("value").toInt(), 1);
    QVERIFY(!decoder.feed("bad\n", &objects, &error));
    QVERIFY(decoder.feed(QByteArray(65536, 'x'), &objects, &error));
    QVERIFY(!decoder.feed("x", &objects, &error));
}

void AdvancedChecks::localNetwork()
{
    TcpDemo tcp; tcp.show();
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("启动本机服务端")) button->click();
    auto *server = tcp.findChild<QTcpServer *>(); QVERIFY(server && server->isListening());
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("连接")) button->click();
    auto *socket = tcp.findChild<QTcpSocket *>(); QVERIFY(socket);
    QTRY_COMPARE(socket->state(), QAbstractSocket::ConnectedState);
    for (auto *button : tcp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("分段发送")) button->click();
    QTRY_VERIFY(tcp.findChild<QPlainTextEdit *>()->toPlainText().contains(QStringLiteral("客户端收到回显")));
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
    UdpDemo udp;
    for (auto *button : udp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("绑定本机端点")) button->click();
    for (auto *button : udp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("发送数据报")) button->click();
    QTRY_VERIFY(udp.findChild<QPlainTextEdit *>()->toPlainText().contains(QStringLiteral("你好，UDP")));
}
#endif

#ifdef ADVANCED_DATABASE
void AdvancedChecks::sqliteTransactions()
{
    QTemporaryDir directory; const QString path = directory.filePath("samples.sqlite");
    SampleRecord record; record.channel = QStringLiteral("CH'1"); record.timeMs = 1000; record.value = 10;
    QString error;
    {
        SampleStore store; QVERIFY2(store.open(path, &error), qPrintable(error));
        QVERIFY(store.insertBatch({record}, &error));
        SampleRecord invalid = record; invalid.value = -1;
        QVERIFY(!store.insertBatch({record, invalid}, &error));
        QList<SampleRecord> rows;
        QVERIFY(store.fetch(record.channel, 0, 2000, 50, 0, &rows, &error)); QCOMPARE(rows.size(), 1);
        record.id = rows.first().id; record.value = 99;
        QVERIFY(store.update(record, &error));
    }
    SampleStore reopened; QVERIFY(reopened.open(path, &error));
    QList<SampleRecord> rows;
    QVERIFY(reopened.fetch(QString(), 0, 2000, 50, 0, &rows, &error)); QCOMPARE(rows.size(), 1); QCOMPARE(rows.first().value, 99.0);
    QVERIFY(reopened.remove(record.id, &error)); QVERIFY(!reopened.remove(record.id, &error));
}
#endif

#ifdef ADVANCED_PROJECTS
void AdvancedChecks::acquisition()
{
    AcquisitionDemo page;
    for (auto *button : page.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("开始采集")) button->click();
    QTest::qWait(450); QVERIFY(page.finish());
    SampleStore store; QString error;
    QVERIFY(store.open(DemoHelpers::dataPath("acquisition.sqlite"), &error));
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
#endif

/** @brief 运行隔离数据目录下的回归检查；argc/argv 为测试参数；返回 QTest 结果码，不写用户目录。 */
int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid()) return 1;
    qputenv("LEARN_ADVANCED_DATA_DIR", directory.path().toUtf8());
    AdvancedChecks checks;
    return QTest::qExec(&checks, argc, argv);
}
#include "advancedchecks.moc"
