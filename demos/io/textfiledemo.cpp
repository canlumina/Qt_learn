#include "textfiledemo.h"
#include "common/demohelpers.h"
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocument>
#include <QVBoxLayout>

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
    if (!DemoHelpers::readUtf8(path, &text, &error)) {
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
    if (!DemoHelpers::writeUtf8(path, editor->toPlainText(), &error)) {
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
