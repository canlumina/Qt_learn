#include "textfiledemo.h"

#include <QApplication>
#include <QFile>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocument>

/** @brief 通过当前项目的接口复查进阶示例的核心行为。 */
class DemoCheck : public QObject {
    Q_OBJECT
private slots:
    /** @brief 验证 UTF-8 文本保存及打开失败时保留编辑。 无参数、无返回值，使用隔离测试数据。 */
    void textFiles();
};

void DemoCheck::textFiles()
{
    QTemporaryDir directory; QVERIFY(directory.isValid());
    const QString path = directory.filePath("text.txt");
    TextFileDemo page;
    auto *editor = page.findChild<QPlainTextEdit *>("textEditor"); QVERIFY(editor);
    editor->setPlainText(QStringLiteral("中文第一行\n第二行 🌱")); editor->document()->setModified(true);
    QVERIFY(page.saveFile(path)); QVERIFY(!editor->document()->isModified());
    QFile saved(path);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(saved.readAll()), editor->toPlainText());
    saved.close();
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
    QFile oversized(directory.filePath("too-large.txt"));
    QVERIFY(oversized.open(QIODevice::WriteOnly));
    QVERIFY(oversized.resize(2 * 1024 * 1024 + 1));
    oversized.close();
    QVERIFY(!page.loadFile(oversized.fileName()));
    QCOMPARE(editor->toPlainText(), unsaved);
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
#include "textfiledemo_check.moc"
