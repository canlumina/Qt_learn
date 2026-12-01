# 01-text：UTF-8 文本编辑器

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

在已有纯文本控件上补齐真实文件操作，理解编辑状态与磁盘内容的区别。

**Qt 模块**：Core / Widgets

**常用 API**：QFile、QSaveFile、QTextDocument::isModified、QFileDialog、Qt 5 QTextCodec / Qt 6 QStringDecoder。

## 数据流

选择路径 → 有界读取 → UTF-8 校验 → 替换编辑器；编辑 → QSaveFile 写入 → commit 成功 → 清除修改标记。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 01-text
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![UTF-8 文本编辑器 默认界面](images/01-text.png)

## 操作与检查

1. 输入中文和换行，观察文件名前的 *。

2. 点击保存，选择自己新建的测试文件；修改后另存为另一份。

3. 打开已保存文件，核对文字；新建或关闭程序时选择取消，确认内容保留。

4. 用不可写路径测试保存失败，确认修改标记仍在；打开无效 UTF-8 或超过 2 MiB 的文件应被拒绝。


## 限制与错误处理

仅面向不超过 2 MiB 的有效 UTF-8 文本，不做编码猜测、富文本或大文件后台加载；切换项目保留编辑器，关闭浏览器才统一询问。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 增加字数、行数和当前编码显示。

- 增加最近打开记录，并处理文件已被外部修改的情况。


## 完整源码

### textfiledemo.h

[打开源码](../../demos/io/textfiledemo.h)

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

[打开源码](../../demos/io/textfiledemo.cpp)

```cpp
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
```

## 本项目复用的代码

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qsavefile.html)

- [Qt 官方文档 2](https://doc.qt.io/qt-6/qtextdocument.html)
