#include "logfiledemo.h"
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QDir>
#include <QStandardPaths>

namespace {
/** @brief 获取学习数据路径并创建父目录；name 为文件名；返回绝对路径，失败返回空串；仅在 GUI 线程调用。 */
QString dataPath(const QString &name)
{
    // 测试和截图通过环境变量隔离数据，正常运行写入应用数据目录。
    QString directory = qEnvironmentVariable("LEARN_ADVANCED_DATA_DIR");
    if (directory.isEmpty())
        directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return QString();
    return QDir(directory).absoluteFilePath(name);
}
}


LogFileDemo::LogFileDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("02 日志记录器：追加文件；显示区仅保留 500 段，清空显示不会删文件。"), this));
    path = new QLineEdit(dataPath("samples.log"), this);
    path->setObjectName("logPath");
    layout->addWidget(path);
    auto *row = new QHBoxLayout;
    auto *choose = new QPushButton(tr("选择路径"), this);
    auto *once = new QPushButton(tr("追加一条"), this);
    auto *start = new QPushButton(tr("开始 / 暂停"), this);
    auto *clear = new QPushButton(tr("清空显示"), this);
    for (auto *button : {choose, once, start, clear}) row->addWidget(button);
    layout->addLayout(row);
    view = new QPlainTextEdit(this);
    view->setReadOnly(true);
    view->setMaximumBlockCount(500);
    status = new QLabel(tr("尚未写入。磁盘日志持续增长，学习结束后请自行管理文件。"), this);
    status->setWordWrap(true);
    layout->addWidget(view, 1);
    layout->addWidget(status);
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { appendSample(); });
    connect(once, &QPushButton::clicked, this, [this] { appendSample(); });
    connect(start, &QPushButton::clicked, this, [this] {
        if (timer->isActive()) timer->stop(); else timer->start();
        path->setEnabled(!timer->isActive());
        status->setText(timer->isActive() ? tr("定时写入中。") : tr("已暂停。"));
    });
    connect(clear, &QPushButton::clicked, view, &QPlainTextEdit::clear);
    connect(choose, &QPushButton::clicked, this, [this] {
        if (timer->isActive()) return;
        const QString selected = QFileDialog::getSaveFileName(this, tr("选择追加日志路径"), path->text());
        if (!selected.isEmpty()) path->setText(selected);
    });
}

bool LogFileDemo::appendSample()
{
    QFile file(path->text());
    const QString line = QDateTime::currentDateTime().toString(Qt::ISODateWithMs) + tr("  模拟采样正常\n");
    const QByteArray bytes = line.toUtf8();
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)
        || file.write(bytes) != bytes.size() || !file.flush()) {
        timer->stop();
        path->setEnabled(true);
        status->setText(tr("追加失败：%1").arg(file.errorString()));
        return false;
    }
    view->appendPlainText(line.trimmed());
    status->setText(tr("追加成功；清空显示不影响文件。"));
    return true;
}
