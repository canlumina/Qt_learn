#include "sampletabledemo.h"

#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证筛选和排序后的源模型删除。 无参数、无返回值，使用隔离测试数据。 */
    void proxyRemoval();
    /** @brief 验证实际导出对逗号、换行和双引号的处理。 无参数、无返回值，使用隔离测试数据。 */
    void csvQuoting();
};

void DemoCheck::proxyRemoval()
{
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

void DemoCheck::csvQuoting()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("table.csv");
    SampleTableDemo page;
    auto *table = page.findChild<QTableView *>("samplesTable");
    QVERIFY(table);
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(table->model());
    QVERIFY(proxy);
    auto *model = qobject_cast<QStandardItemModel *>(proxy->sourceModel());
    QVERIFY(model);
    model->setRowCount(1);
    QVERIFY(model->setData(model->index(0, 1), QStringLiteral("a,\"b\"\nc")));

    QPushButton *exportButton = nullptr;
    for (auto *button : page.findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("导出 CSV"))
            exportButton = button;
    }
    QVERIFY(exportButton);
    // 在文件选择器的事件循环内选中临时文件，超时则关闭选择器。
    QTimer::singleShot(0, &page, [&page, path] {
        auto *dialog = page.findChild<QFileDialog *>();
        if (!dialog)
            return;
        dialog->selectFile(path);
        QTimer::singleShot(1000, dialog, &QDialog::reject);
        QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
    });
    exportButton->click();

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(QString::fromUtf8(file.readAll()).contains(QStringLiteral("\"a,\"\"b\"\"\nc\"")));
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
#include "sampletabledemo_check.moc"
