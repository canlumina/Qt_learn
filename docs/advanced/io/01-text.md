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

# TextFileDemo 声明了 Q_OBJECT。AUTOMOC 让 CMake 自动调用 Qt 的 moc，
# 生成信号、槽及 tr() 所需的元对象代码。
set(CMAKE_AUTOMOC ON)

# 先确定可用的 Qt 主版本，再加载该版本的 Widgets 构建目标。
# 需要指定某套 Qt 时，在配置阶段通过 CMAKE_PREFIX_PATH 传入安装路径。
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# 当前项目包含程序入口和编辑器的全部源码，可从此目录单独配置和构建。
add_executable(textfiledemo
    main.cpp
    textfiledemo.h
    textfiledemo.cpp
)
target_compile_features(textfiledemo PRIVATE cxx_std_17)
# Widgets 目标会传递所需的 QtGui、QtCore 依赖，供界面和文件读写代码使用。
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
 * @brief 启动 UTF-8 文本编辑器，或按命令行选项保存启动界面
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 0 表示正常退出或截图成功，1 表示截图失败
 * @note QApplication 必须先于窗口创建，并在窗口销毁前保持有效。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // 沿用原进阶示例的组织名和应用名，保持 Qt 应用标识一致。
    app.setOrganizationName(QStringLiteral("QtLearn"));
    app.setApplicationName(QStringLiteral("advanced_examples"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("将实际启动界面保存为 PNG"),
        QStringLiteral("file")});
    parser.process(app);
    const bool capture = parser.isSet(QStringLiteral("screenshot"));
    if (capture) {
        // 文档截图使用固定的样式和字体，便于在同一环境复现界面。
        app.setStyle(QStringLiteral("Fusion"));
        app.setFont(QFont(QStringLiteral("Noto Sans CJK SC"), 10));
    }

    TextFileDemo window;
    window.setWindowTitle(QStringLiteral("UTF-8 文本编辑器"));
    window.resize(950, 740);
    window.show();

    if (capture) {
        const QString path = parser.value(QStringLiteral("screenshot"));
        // 在事件循环启动后执行一次截图，为窗口布局和绘制留出时间。
        // path 按值捕获。以 window 作为回调上下文，窗口销毁后回调不会执行。
        // 回调没有参数，通过退出码报告目录创建或 PNG 保存结果。
        QTimer::singleShot(700, &window, [&app, &window, path] {
            const bool saved = !path.isEmpty() && QDir().mkpath(QFileInfo(path).absolutePath())
                && window.grab().save(path, "PNG");
            app.exit(saved ? 0 : 1);
        });
    }
    // 进入事件循环，处理按钮点击、窗口绘制、计时器及关闭请求。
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

/**
 * @brief 提供打开、编辑和保存功能的 UTF-8 纯文本编辑器
 *
 * QPlainTextEdit 负责界面编辑，其 QTextDocument 记录修改状态。
 * currentPath 记录最近一次成功打开或保存的路径，空路径表示未命名文档。
 * 窗口通过 Qt 的父子对象机制管理子控件的生命周期。
 */
class TextFileDemo : public QWidget {
    Q_OBJECT
public:
    /**
     * @brief 创建子控件、布局，并连接按钮与编辑操作
     * @param parent 父窗口，为 nullptr 时创建顶层窗口
     * @note 构造函数无返回值。在 GUI 线程创建，子控件由本窗口管理。
     */
    explicit TextFileDemo(QWidget *parent = nullptr);

    /**
     * @brief 读取文件，校验成功后替换当前正文
     * @param path 要打开的普通文本文件路径
     * @return 成功返回 true。失败返回 false，保留原正文、路径和修改状态。
     * @note 本函数同步读文件。交互入口应先调用 canClose() 处理未保存修改。
     */
    bool loadFile(const QString &path);

    /**
     * @brief 将编辑器中的全文编码为 UTF-8 后保存
     * @param path 保存目标路径，由调用方提供
     * @return 文件提交成功返回 true。失败返回 false，并保留现有修改状态。
     * @note 成功后更新当前路径并清除修改标记。在 GUI 线程调用。
     */
    bool saveFile(const QString &path);

    /**
     * @brief 判断能否离开当前文档，必要时询问如何处理未保存修改
     * @return 无修改、保存成功或选择丢弃时返回 true。取消或保存失败时返回 false。
     * @note 无参数。可能弹出模态窗口，应在 GUI 线程调用。
     */
    bool canClose();
protected:
    /**
     * @brief 响应窗口关闭请求，在离开前处理未保存修改
     * @param event Qt 传入的关闭事件，通过 accept() 或 ignore() 回复
     * @note 无返回值。忽略事件时，窗口保持打开，可继续编辑或重试保存。
     */
    void closeEvent(QCloseEvent *event) override;
private:
    /**
     * @brief 获取保存路径并调用 saveFile()
     * @param saveAs 为 true 时总是询问新路径，为 false 时优先使用当前路径
     * @return 保存成功返回 true。取消选择或写入失败时返回 false。
     * @note 取消路径选择时，不会调用 saveFile()。
     */
    bool saveCurrent(bool saveAs = false);

    /**
     * @brief 按当前路径和 QTextDocument 的修改状态刷新路径标签
     * @note 无参数、无返回值。此函数只刷新显示。
     */
    void updateCaption();

    QPlainTextEdit *editor;  // 编辑正文，通过 document() 获得修改状态。
    QLabel *caption;        // 显示当前路径或“未命名文档”，有修改时添加 *。
    QLabel *status;         // 显示最近一次打开或保存的结果。
    QString currentPath;    // 当前文件路径，首次保存前可为空。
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
// 文件读写辅助函数只供本文件使用。它们返回数据或错误说明，由窗口决定如何显示。

/**
 * @brief 读取普通文件并验证 UTF-8 编码，成功后返回解码文本
 * @param path 待读取的文件路径
 * @param[out] text 解码结果，仅在成功时写入，指针不能为空
 * @param[out] error 失败原因，仅在失败时写入，指针不能为空
 * @param limit 允许读取的最大字节数，默认 2 MiB，包含文件开头的 BOM
 * @return 读取和校验均成功时返回 true，其余情况返回 false。
 * @note 同步读取，小文件上限限制了读取与解码的工作量。QFile 离开作用域时自动关闭。
 */
bool readUtf8(const QString &path, QString *text, QString *error, qint64 limit = 2 * 1024 * 1024)
{
    // 先排除目录、设备和命名管道这类非常规文件。
    if (!QFileInfo(path).isFile()) {
        *error = QStringLiteral("请选择已存在的普通文本文件。");
        return false;
    }
    // QFile 读出原始字节，之后再由 UTF-8 解码器转换成 QString。
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    if (limit < 0 || file.size() > limit) {
        *error = QStringLiteral("文件超过本示例的大小限制。");
        return false;
    }
    // file.size() 只是检查时的大小。尝试多读一个字节，就能识别读取时
    // 超过上限的情况，同时仍然限制分配给读取缓冲区的大小。
    QByteArray bytes = file.read(limit + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > limit) {
        *error = QStringLiteral("读取失败或文件在读取期间超过大小限制。");
        return false;
    }
    // 一些编辑器在 UTF-8 文件开头写入 EF BB BF。跳过这个编码标记，
    // 让正文从第一个实际字符开始。保存时 toUtf8() 不额外写入 BOM。
    if (bytes.startsWith("\xEF\xBB\xBF"))
        bytes.remove(0, 3);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // Qt 6 用 QStringDecoder。整份文件一次解码，Stateless 会把
    // 文件末尾不完整的多字节字符视为错误，无需等待下一段输入。
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder.decode(bytes);
    const bool invalid = decoder.hasError();
#else
    // Qt 5 用 QTextCodec。invalidChars 表示非法编码，remainingChars
    // 表示还没凑成完整字符的尾部字节。两种情况都应拒绝。
    QTextCodec::ConverterState state;
    const QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    const bool invalid = state.invalidChars != 0 || state.remainingChars != 0;
#endif
    // NUL 本身可由 UTF-8 表示，但本示例把它当作文件可能不是纯文本的信号。
    if (invalid || decoded.contains(QChar::Null)) {
        *error = QStringLiteral("只接受有效 UTF-8 文本，不接受含 NUL 的二进制文件。");
        return false;
    }
    // 所有检查通过才写入输出参数，让调用方决定何时替换编辑器内容。
    *text = decoded;
    return true;
}

/**
 * @brief 将整份文本写入临时文件，写全后提交为目标文件
 * @param path 保存目标路径
 * @param text 当前正文，由 QString 转换成 UTF-8 字节
 * @param[out] error 失败时接收 QFileDevice 提供的错误说明，指针不能为空
 * @return 写入完整并提交成功时返回 true，其余情况返回 false。
 * @note 同步写入。QSaveFile 默认不启用直接覆盖回退，未提交的临时文件会自动清理。
 */
bool writeUtf8(const QString &path, const QString &text, QString *error)
{
    QSaveFile file(path);
    const QByteArray bytes = text.toUtf8();
    // || 从左到右短路求值。打开失败就跳过写入，写入字节数不一致就跳过
    // commit()。只有写全才会尝试用新文件替换目标，commit() 也可能失败。
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}
}


TextFileDemo::TextFileDemo(QWidget *parent) : QWidget(parent)
{
    // 垂直布局从上到下放说明、按钮行、路径、正文和状态。控件的父对象
    // 是 this，按钮行由上层布局接管，窗口销毁时会一并清理。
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
    // 对象名便于回归测试定位编辑器。
    editor->setObjectName("textEditor");
    editor->setPlaceholderText(tr("输入中文，点击保存；未保存时文件名前显示 *。"));
    status = new QLabel(tr("就绪"), this);
    status->setWordWrap(true);
    layout->addWidget(caption);
    // 伸缩因子为 1，让编辑区获得窗口增大后多出来的垂直空间。
    layout->addWidget(editor, 1);
    layout->addWidget(status);

    // 四个按钮回调都在 GUI 线程执行，忽略 clicked 的 checked 参数，
    // 也不返回结果。this 既是回调上下文，也是 lambda 访问控件的入口。
    // 新建先处理旧正文，通过后清空路径并将空白文档视为初始状态。
    connect(create, &QPushButton::clicked, this, [this] {
        if (!canClose()) return;
        currentPath.clear();
        editor->clear();
        editor->document()->setModified(false);
        updateCaption();
    });
    // 打开先处理未保存修改，再显示文件对话框。返回空路径表示用户取消，
    // 选中文件后则交给 loadFile() 读取和校验。
    connect(open, &QPushButton::clicked, this, [this] {
        if (!canClose()) return;
        const QString path = QFileDialog::getOpenFileName(this, tr("打开 UTF-8 文本"));
        if (!path.isEmpty()) loadFile(path);
    });
    // 保存沿用当前文件名。另存为传入 true，强制再次选择路径。
    connect(save, &QPushButton::clicked, this, [this] { saveCurrent(); });
    connect(saveAs, &QPushButton::clicked, this, [this] { saveCurrent(true); });
    // 只在“已修改”状态切换时刷新 *。updateCaption() 直接读取文档状态，
    // 因此槽函数无需接收 modificationChanged 信号携带的 bool。
    connect(editor->document(), &QTextDocument::modificationChanged, this, &TextFileDemo::updateCaption);
    updateCaption();
}

bool TextFileDemo::loadFile(const QString &path)
{
    // 用局部变量接收读取结果。遇到格式错误、文件太大或路径无效时，
    // 只更新状态栏，避免用空内容覆盖正在编辑的正文。
    QString text, error;
    if (!readUtf8(path, &text, &error)) {
        status->setText(tr("打开失败：%1").arg(error));
        return false;
    }
    // setPlainText() 替换全文并清空原来的撤销历史。读取到的内容作为
    // 新基准，修改标记置为 false。路径赋值完成后重新刷新标签。
    editor->setPlainText(text);
    editor->document()->setModified(false);
    currentPath = path;
    updateCaption();
    status->setText(tr("已按 UTF-8 读取。"));
    return true;
}

bool TextFileDemo::saveFile(const QString &path)
{
    // toPlainText() 从编辑器取得全文。另存为时也只在写入成功后
    // 变更 currentPath，保存失败后还能继续使用原来的路径和修改状态。
    QString error;
    if (!writeUtf8(path, editor->toPlainText(), &error)) {
        status->setText(tr("保存失败：%1").arg(error));
        return false;
    }
    // 文件已成功提交，现在才更新路径并去掉 *。
    currentPath = path;
    editor->document()->setModified(false);
    updateCaption();
    status->setText(tr("已提交完整 UTF-8 文件。"));
    return true;
}

bool TextFileDemo::saveCurrent(bool saveAs)
{
    // 未命名文档第一次保存时也要询问路径。对话框返回空字符串时，
    // && 的短路规则确保不会进入实际写入流程。
    QString path = currentPath;
    if (saveAs || path.isEmpty())
        path = QFileDialog::getSaveFileName(this, tr("保存 UTF-8 文本"), path);
    return !path.isEmpty() && saveFile(path);
}

bool TextFileDemo::canClose()
{
    // 新建、打开、关闭共用这一判断。正文没有未保存的修改时直接放行。
    if (!editor->document()->isModified()) return true;
    const auto choice = QMessageBox::question(this, tr("未保存修改"), tr("保存当前文档后再继续吗？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
    // 选择保存后，还可能取消选路径或遇到写入失败，此时阻止后续操作。
    if (choice == QMessageBox::Save) return saveCurrent();
    // “丢弃”只允许后续操作继续，清除或替换正文由新建、打开或关闭完成。
    return choice == QMessageBox::Discard;
}

void TextFileDemo::updateCaption()
{
    // 标签完全由文档状态和路径生成。* 表示正文有尚未保存的修改。
    caption->setText((editor->document()->isModified() ? QStringLiteral("* ") : QString())
        + (currentPath.isEmpty() ? tr("未命名文档") : currentPath));
}

void TextFileDemo::closeEvent(QCloseEvent *event)
{
    // Qt 在窗口收到关闭请求时调用此函数。只有通过确认才接受关闭事件。
    if (canClose())
        event->accept();
    else
        event->ignore();
}
```

## Qt 官方文档

- [qsavefile](https://doc.qt.io/qt-6/qsavefile.html)
- [qtextdocument](https://doc.qt.io/qt-6/qtextdocument.html)
