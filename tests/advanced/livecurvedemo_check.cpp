#include "livecurvedemo.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证曲线缓存上限与清空。 无参数、无返回值，使用隔离测试数据。 */
    void curveCapacity();
};

void DemoCheck::curveCapacity()
{
    CurveCanvas curve;
    for (int i = 0; i < 400; ++i) curve.appendValue(i % 100);
    QCOMPARE(curve.pointCount(), 300); curve.clearValues(); QCOMPARE(curve.pointCount(), 0);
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
#include "livecurvedemo_check.moc"
