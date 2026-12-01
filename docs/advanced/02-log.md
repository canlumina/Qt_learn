# 02-log：追加日志记录器

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

区分日志文件和显示窗口，练习追加写入、定时任务、错误处理及显示容量控制。

**Qt 模块**：Core / Widgets

**常用 API**：QFile、QIODevice::Append、QTimer、QDateTime、QPlainTextEdit::setMaximumBlockCount。

## 数据流

按钮或一秒定时器 → 生成带时间的模拟日志 → QFile Append 写入并 flush → 成功后追加显示。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 02-log
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![追加日志记录器 默认界面](images/02-log.png)

## 操作与检查

1. 确认路径指向学习目录或新建测试文件，点击追加一条。

2. 开始定时追加，暂停后再继续；用文本编辑器查看日志是否累积。

3. 清空显示并再次追加，确认旧文件内容保留。

4. 停止后将路径改为不存在的父目录，确认失败可见且定时器停止。


## 限制与错误处理

显示最多 500 段；磁盘文件持续追加，未实现日志轮转或后台写入。每次打开、写入、flush 后关闭文件；小批量学习数据使用 GUI 线程。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 按日期或文件大小轮转日志。

- 把磁盘写入移到工作线程，同时设计队列上限和退出刷新。


## 完整源码

### logfiledemo.h

[打开源码](../../demos/io/logfiledemo.h)

```cpp
#ifndef LOGFILEDEMO_H
#define LOGFILEDEMO_H
#include <QWidget>
class QPlainTextEdit;
class QTimer;
class QLabel;
class QLineEdit;
/** @brief 按秒追加模拟日志，显示区和磁盘文件分别管理。 */
class LogFileDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建日志页面；parent 管理子对象；无返回值，不自动启动写入。 */
    explicit LogFileDemo(QWidget *parent = nullptr);
    /** @brief 向所选路径追加一条模拟日志；成功返回 true，失败暂停定时器并保留错误提示。 */
    bool appendSample();
private:
    QLineEdit *path;
    QPlainTextEdit *view;
    QTimer *timer;
    QLabel *status;
};
#endif
```

### logfiledemo.cpp

[打开源码](../../demos/io/logfiledemo.cpp)

```cpp
#include "logfiledemo.h"
#include "common/demohelpers.h"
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

LogFileDemo::LogFileDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("02 日志记录器：追加文件；显示区仅保留 500 段，清空显示不会删文件。"), this));
    path = new QLineEdit(DemoHelpers::dataPath("samples.log"), this);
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
```

## 本项目复用的代码

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qfile.html)
