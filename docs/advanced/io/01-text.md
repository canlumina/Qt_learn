# 01-text UTF-8 文本编辑器

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

在已有纯文本控件上补齐真实文件操作，理解编辑状态与磁盘内容的区别。

使用的 Qt 模块为 Core / Widgets

常用 API 包括 QFile、QSaveFile、QTextDocument::isModified、QFileDialog、Qt 5 QTextCodec / Qt 6 QStringDecoder。

## 数据流

选择路径 → 有界读取 → UTF-8 校验 → 替换编辑器；编辑 → QSaveFile 写入 → commit 成功 → 清除修改标记。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/io/01-text -B build/advanced/01-text/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/01-text/build
./build/advanced/01-text/build/textfiledemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/io/01-text/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![UTF-8 文本编辑器启动界面](../images/01-text.png)

## 操作与检查

1. 输入中文和换行，观察文件名前的 *。
2. 点击保存，选择自己新建的测试文件；修改后另存为另一份。
3. 打开已保存文件，核对文字；新建或关闭程序时选择取消，确认内容保留。
4. 用不可写路径测试保存失败，确认修改标记仍在；打开无效 UTF-8 或超过 2 MiB 的文件应被拒绝。

## 限制与错误处理

仅面向不超过 2 MiB 的有效 UTF-8 文本。新建、打开和关闭窗口时，程序会询问如何处理未保存的编辑。

## 继续练习

- 增加字数、行数和当前编码显示。
- 增加最近打开记录，并处理文件已被外部修改的情况。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/io/01-text/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(textfiledemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(textfiledemo
    main.cpp
    textfiledemo.h
    textfiledemo.cpp
)
target_compile_features(textfiledemo PRIVATE cxx_std_17)
target_link_libraries(textfiledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
```

### main.cpp

[打开文件](../../../examples/advanced/io/01-text/main.cpp)

```cpp
#include "textfiledemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动UTF-8 文本编辑器，也可捕获实际启动界面
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 0 表示正常退出或截图成功，1 表示截图失败
 * @note 先创建 QApplication，再于 GUI 线程创建窗口和截图。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("QtLearn"));
    app.setApplicationName(QStringLiteral("advanced_examples"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("将实际启动界面保存为 PNG"),
        QStringLiteral("file")});
    parser.process(app);
    const bool capture = parser.isSet(QStringLiteral("screenshot"));
    if (capture) {
        app.setStyle(QStringLiteral("Fusion"));
        app.setFont(QFont(QStringLiteral("Noto Sans CJK SC"), 10));
    }

    TextFileDemo window;
    window.setWindowTitle(QStringLiteral("UTF-8 文本编辑器"));
    window.resize(950, 740);
    window.show();

    if (capture) {
        const QString path = parser.value(QStringLiteral("screenshot"));
        QTimer::singleShot(700, &window, [&app, &window, path] {
            const bool saved = !path.isEmpty() && QDir().mkpath(QFileInfo(path).absolutePath())
                && window.grab().save(path, "PNG");
            app.exit(saved ? 0 : 1);
        });
    }
    return app.exec();
}
```

### textfiledemo.h

[打开文件](../../../examples/advanced/io/01-text/textfiledemo.h)

```cpp
#ifndef TEXTFILEDEMO_H
#define TEXTFILEDEMO_H
#include <QWidget>
class QLabel;
class QPlainTextEdit;

/** @brief 小型 UTF-8 编辑器；完整文档保存使用 QSaveFile。 */
class TextFileDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建编辑页面；parent 管理所有子控件；无返回值，仅 GUI 线程调用。 */
    explicit TextFileDemo(QWidget *parent = nullptr);
    /** @brief 读取 path 并替换正文；成功返回 true；调用方先确认未保存修改，失败保留原文。 */
    bool loadFile(const QString &path);
    /** @brief 保存到 path；成功返回 true 并清除修改标记，失败保留修改状态。 */
    bool saveFile(const QString &path);
    /** @brief 询问未保存修改；允许离开返回 true，取消或保存失败返回 false；可能显示模态提示。 */
    bool canClose();
protected:
    /** @brief 关闭顶层窗口前处理未保存数据；event 为 Qt 关闭事件；无返回值，失败时保留窗口。 */
    void closeEvent(QCloseEvent *event) override;
private:
    /** @brief 选择当前路径或另存为路径；成功返回 true；取消不写文件。 */
    bool saveCurrent(bool saveAs = false);
    /** @brief 更新路径及修改标记；无参数、无返回值；仅更新界面。 */
    void updateCaption();
    QPlainTextEdit *editor;
    QLabel *caption;
    QLabel *status;
    QString currentPath;
};
#endif
```

### textfiledemo.cpp

[打开文件](../../../examples/advanced/io/01-text/textfiledemo.cpp)

```cpp
#include "textfiledemo.h"
#include <QCloseEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringDecoder>
#else
#include <QTextCodec>
#endif

namespace {
/** @brief 有界读取 UTF-8 文本；path 为文件路径，text/error 接收结果；成功返回 true；不修改原文件。 */
bool readUtf8(const QString &path, QString *text, QString *error, qint64 limit = 2 * 1024 * 1024)
{
    // 本页只读取普通文件，避免在 GUI 线程打开设备或等待命名管道数据。
    if (!QFileInfo(path).isFile()) {
        *error = QStringLiteral("请选择已存在的普通文本文件。");
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    if (limit < 0 || file.size() > limit) {
        *error = QStringLiteral("文件超过本示例的大小限制。");
        return false;
    }
    QByteArray bytes = file.read(limit + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > limit) {
        *error = QStringLiteral("读取失败或文件在读取期间超过大小限制。");
        return false;
    }
    if (bytes.startsWith("\xEF\xBB\xBF"))
        bytes.remove(0, 3);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // 整个文件一次解码；Stateless 也将文件末尾不完整的 UTF-8 序列视为错误。
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder.decode(bytes);
    const bool invalid = decoder.hasError();
#else
    QTextCodec::ConverterState state;
    const QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    const bool invalid = state.invalidChars != 0 || state.remainingChars != 0;
#endif
    if (invalid || decoded.contains(QChar::Null)) {
        *error = QStringLiteral("只接受有效 UTF-8 文本，不接受含 NUL 的二进制文件。");
        return false;
    }
    *text = decoded;
    return true;
}

/** @brief 原子写入 UTF-8；path/text 为目标和正文，error 接收失败原因；成功返回 true；不启用直接覆盖回退。 */
bool writeUtf8(const QString &path, const QString &text, QString *error)
{
    QSaveFile file(path);
    const QByteArray bytes = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}
}


TextFileDemo::TextFileDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("01 UTF-8 文本编辑器：最大 2 MiB；保存成功后才清除修改标记。"), this));
    auto *row = new QHBoxLayout;
    auto *create = new QPushButton(tr("新建"), this);
    auto *open = new QPushButton(tr("打开"), this);
    auto *save = new QPushButton(tr("保存"), this);
    auto *saveAs = new QPushButton(tr("另存为"), this);
    for (auto *button : {create, open, save, saveAs}) row->addWidget(button);
    layout->addLayout(row);
    caption = new QLabel(this);
    caption->setWordWrap(true);
    editor = new QPlainTextEdit(this);
    editor->setObjectName("textEditor");
    editor->setPlaceholderText(tr("输入中文，点击保存；未保存时文件名前显示 *。"));
    status = new QLabel(tr("就绪"), this);
    status->setWordWrap(true);
    layout->addWidget(caption);
    layout->addWidget(editor, 1);
    layout->addWidget(status);
    // 新建和打开都先处理旧文档的修改；取消时保持当前编辑器。
    connect(create, &QPushButton::clicked, this, [this] {
        if (!canClose()) return;
        currentPath.clear();
        editor->clear();
        editor->document()->setModified(false);
        updateCaption();
    });
    connect(open, &QPushButton::clicked, this, [this] {
        if (!canClose()) return;
        const QString path = QFileDialog::getOpenFileName(this, tr("打开 UTF-8 文本"));
        if (!path.isEmpty()) loadFile(path);
    });
    connect(save, &QPushButton::clicked, this, [this] { saveCurrent(); });
    connect(saveAs, &QPushButton::clicked, this, [this] { saveCurrent(true); });
    connect(editor->document(), &QTextDocument::modificationChanged, this, &TextFileDemo::updateCaption);
    updateCaption();
}

bool TextFileDemo::loadFile(const QString &path)
{
    QString text, error;
    if (!readUtf8(path, &text, &error)) {
        status->setText(tr("打开失败：%1").arg(error));
        return false;
    }
    editor->setPlainText(text);
    editor->document()->setModified(false);
    currentPath = path;
    updateCaption();
    status->setText(tr("已按 UTF-8 读取。"));
    return true;
}

bool TextFileDemo::saveFile(const QString &path)
{
    QString error;
    if (!writeUtf8(path, editor->toPlainText(), &error)) {
        status->setText(tr("保存失败：%1").arg(error));
        return false;
    }
    currentPath = path;
    editor->document()->setModified(false);
    updateCaption();
    status->setText(tr("已提交完整 UTF-8 文件。"));
    return true;
}

bool TextFileDemo::saveCurrent(bool saveAs)
{
    QString path = currentPath;
    if (saveAs || path.isEmpty())
        path = QFileDialog::getSaveFileName(this, tr("保存 UTF-8 文本"), path);
    return !path.isEmpty() && saveFile(path);
}

bool TextFileDemo::canClose()
{
    if (!editor->document()->isModified()) return true;
    const auto choice = QMessageBox::question(this, tr("未保存修改"), tr("保存当前文档后再继续吗？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
    if (choice == QMessageBox::Save) return saveCurrent();
    return choice == QMessageBox::Discard;
}

void TextFileDemo::updateCaption()
{
    caption->setText((editor->document()->isModified() ? QStringLiteral("* ") : QString())
        + (currentPath.isEmpty() ? tr("未命名文档") : currentPath));
}

void TextFileDemo::closeEvent(QCloseEvent *event)
{
    if (canClose())
        event->accept();
    else
        event->ignore();
}
```

## Qt 官方文档

- [qsavefile](https://doc.qt.io/qt-6/qsavefile.html)
- [qtextdocument](https://doc.qt.io/qt-6/qtextdocument.html)
