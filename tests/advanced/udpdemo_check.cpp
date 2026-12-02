#include "udpdemo.h"

#include <QApplication>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证本机 UDP 数据报收发。 无参数、无返回值，使用隔离测试数据。 */
    void loopback();
};

void DemoCheck::loopback()
{
    UdpDemo udp;
    for (auto *button : udp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("绑定本机端点")) button->click();
    for (auto *button : udp.findChildren<QPushButton *>()) if (button->text() == QStringLiteral("发送数据报")) button->click();
    QTRY_VERIFY(udp.findChild<QPlainTextEdit *>()->toPlainText().contains(QStringLiteral("你好，UDP")));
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
#include "udpdemo_check.moc"
