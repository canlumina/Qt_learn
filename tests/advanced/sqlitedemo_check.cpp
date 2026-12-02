#include "sqlitedemo.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证 SQLite 参数绑定、回滚和持久化。 无参数、无返回值，使用隔离测试数据。 */
    void sqliteTransactions();
};

void DemoCheck::sqliteTransactions()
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
#include "sqlitedemo_check.moc"
