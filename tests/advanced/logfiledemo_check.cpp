#include "logfiledemo.h"

#include <QApplication>
#include <QFile>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证日志追加和写入失败。 无参数、无返回值，使用隔离测试数据。 */
    void appendLog();
};

void DemoCheck::appendLog()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    LogFileDemo log;
    auto *logPath = log.findChild<QLineEdit *>("logPath"); QVERIFY(logPath);
    logPath->setText(directory.filePath("samples.log"));
    QVERIFY(log.appendSample()); QVERIFY(log.appendSample());
    QFile saved(logPath->text());
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const QString contents = QString::fromUtf8(saved.readAll());
    QCOMPARE(contents.count(QStringLiteral("模拟采样正常")), 2);
    logPath->setText(directory.filePath("missing/samples.log"));
    QVERIFY(!log.appendSample());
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
#include "logfiledemo_check.moc"
