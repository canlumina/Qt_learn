# 02-log 追加日志记录器

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

区分日志文件和显示窗口，练习追加写入、定时任务、错误处理及显示容量控制。

使用的 Qt 模块为 Core / Widgets

常用 API 包括 QFile、QIODevice::Append、QTimer、QDateTime、QPlainTextEdit::setMaximumBlockCount。

## 数据流

按钮或一秒定时器 → 生成带时间的模拟日志 → QFile Append 写入并 flush → 成功后追加显示。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/io/02-log -B build/advanced/02-log/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/02-log/build
./build/advanced/02-log/build/logfiledemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/io/02-log/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![追加日志记录器启动界面](../images/02-log.png)

## 操作与检查

1. 确认路径指向学习目录或新建测试文件，点击追加一条。
2. 开始定时追加，暂停后再继续；用文本编辑器查看日志是否累积。
3. 清空显示并再次追加，确认旧文件内容保留。
4. 停止后将路径改为不存在的父目录，确认失败可见且定时器停止。

## 限制与错误处理

显示最多 500 段；磁盘文件持续追加，未实现日志轮转或后台写入。每次打开、写入、flush 后关闭文件；小批量学习数据使用 GUI 线程。

## 继续练习

- 按日期或文件大小轮转日志。
- 把磁盘写入移到工作线程，同时设计队列上限和退出刷新。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/io/02-log/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(logfiledemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(logfiledemo
    main.cpp
    logfiledemo.h
    logfiledemo.cpp
)
target_compile_features(logfiledemo PRIVATE cxx_std_17)
target_link_libraries(logfiledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
```

### main.cpp

[打开文件](../../../examples/advanced/io/02-log/main.cpp)

```cpp
#include "logfiledemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动追加日志记录器，也可捕获实际启动界面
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

    LogFileDemo window;
    window.setWindowTitle(QStringLiteral("追加日志记录器"));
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

### logfiledemo.h

[打开文件](../../../examples/advanced/io/02-log/logfiledemo.h)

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

[打开文件](../../../examples/advanced/io/02-log/logfiledemo.cpp)

```cpp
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
```

## Qt 官方文档

- [qfile](https://doc.qt.io/qt-6/qfile.html)
