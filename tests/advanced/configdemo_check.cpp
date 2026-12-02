#include "configdemo.h"

#include <QApplication>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证非法配置拒绝及中文配置恢复。 无参数、无返回值，使用隔离测试数据。 */
    void configPersistence();
};

void DemoCheck::configPersistence()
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
#include "configdemo_check.moc"
