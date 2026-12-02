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
