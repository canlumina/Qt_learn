# 11-history 历史数据分页与批量事务

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

在记录管理基础上练习批量插入、条件查询、稳定分页和导出当前页。

使用的 Qt 模块为 Sql / Widgets / QSQLITE 插件

常用 API 包括 QSqlDatabase::transaction / commit / rollback、绑定 LIMIT/OFFSET、QDateTimeEdit、索引。

## 数据流

100 条模拟记录 → 单事务插入 → 通道及时间条件 → LIMIT/OFFSET 每页 50 条 → 当前页 CSV。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/database/11-history -B build/advanced/11-history/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/11-history/build
./build/advanced/11-history/build/historydemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/database/11-history/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![历史数据分页与批量事务启动界面](../images/11-history.png)

## 操作与检查

1. 打开数据库，点击插入 100 条。
2. 查询全部通道，再选择 CH1 和一个时间范围。
3. 上一页、下一页，观察每页最多 50 条及稳定时间、ID 排序。
4. 导出当前页；同时打开练习 10，刷新观察共享数据库的变化。

## 限制与错误处理

时间闭区间，通道非空时精确匹配；修改筛选条件后先点击查询再翻页。OFFSET 适合小数据学习，数据很大时需要游标分页。未自动清理磁盘历史。

## 继续练习

- 比较通道时间索引与无索引的执行计划。
- 改用时间和 ID 作为游标分页，并加后台查询取消。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/database/11-history/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(historydemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(historydemo
    main.cpp
    historydemo.h
    historydemo.cpp
)
target_compile_features(historydemo PRIVATE cxx_std_17)
target_link_libraries(historydemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)
```

### main.cpp

[打开文件](../../../examples/advanced/database/11-history/main.cpp)

```cpp
#include "historydemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动历史数据分页与批量事务，也可捕获实际启动界面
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

    HistoryDemo window;
    window.setWindowTitle(QStringLiteral("历史数据分页与批量事务"));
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

### historydemo.h

[打开文件](../../../examples/advanced/database/11-history/historydemo.h)

```cpp
#ifndef HISTORYDEMO_H
#define HISTORYDEMO_H
#include <QWidget>
class QLineEdit;
class QDateTimeEdit;
class QStandardItemModel;
class QLabel;
#include <QList>
#include <QSqlDatabase>
#include <QString>

struct SampleRecord {
    qint64 id = 0;
    qint64 timeMs = 0;
    QString channel;
    double value = 0;
};

/** @brief 仅在创建它的线程使用的 SQLite 采样仓库；查询均为局部对象。 */
class SampleStore {
public:
    /** @brief 创建唯一连接名；无参数、无返回值，此时不创建数据库文件。 */
    SampleStore();
    /** @brief 关闭连接并从 Qt 连接表移除；无参数、无返回值，不得保留外部查询引用。 */
    ~SampleStore();
    SampleStore(const SampleStore &) = delete;
    SampleStore &operator=(const SampleStore &) = delete;
    /** @brief 打开 path 并建表、索引；error 接收错误；成功返回 true；只在所属线程调用。 */
    bool open(const QString &path, QString *error);
    /** @brief 插入 records 并使用事务保证整批成功；error 接收原因；成功返回 true。 */
    bool insertBatch(const QList<SampleRecord> &records, QString *error);
    /** @brief 按通道及闭区间毫秒时间分页查询；channel 空串表示全部；limit 为 1～1000，offset 非负；成功返回 true。 */
    bool fetch(const QString &channel, qint64 from, qint64 to, int limit, int offset,
        QList<SampleRecord> *records, QString *error) const;
private:
    /** @brief 释放连接句柄再移除命名连接；无参数、无返回值，只在无查询存活时调用。 */
    void close();
    /** @brief 检查记录范围；record 为待写内容，error 接收原因；有效返回 true。 */
    bool validate(const SampleRecord &record, QString *error) const;
    QString connectionName;
    QSqlDatabase database;
};

/** @brief 学习时间范围、通道筛选、分页、事务以及当前页 CSV 导出。 */
class HistoryDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建历史查询界面；parent 管理对象；无返回值，不自动建库或写数据。 */
    explicit HistoryDemo(QWidget *parent = nullptr);
private:
    /** @brief 按当前条件读取一页；无参数、无返回值，失败不覆盖已有结果。 */
    void queryPage();
    SampleStore store;
    QLineEdit *channel;
    QDateTimeEdit *from;
    QDateTimeEdit *to;
    QStandardItemModel *model;
    QLabel *status;
    bool ready = false;
    int page = 0;
};
#endif
```

### historydemo.cpp

[打开文件](../../../examples/advanced/database/11-history/historydemo.cpp)

```cpp
#include "historydemo.h"
#include <QDateTimeEdit>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QAbstractItemModel>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <cmath>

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

/** @brief 导出模型当前顺序的全部行列为带引用的 CSV；失败通过 error 返回；不改变模型。 */
bool exportCsv(const QString &path, const QAbstractItemModel *model, QString *error)
{
    // 所有字段都加双引号，字段内双引号翻倍，保留逗号和换行。
    QString csv;
    for (int row = -1; row < model->rowCount(); ++row) {
        QStringList cells;
        for (int column = 0; column < model->columnCount(); ++column) {
            QString cell = row < 0 ? model->headerData(column, Qt::Horizontal).toString()
                                  : model->index(row, column).data().toString();
            cell.replace('"', QStringLiteral("\"\""));
            cells << QStringLiteral("\"") + cell + QStringLiteral("\"");
        }
        csv += cells.join(',') + '\n';
    }
    return writeUtf8(path, csv, error);
}
}


SampleStore::SampleStore() : connectionName(QUuid::createUuid().toString(QUuid::WithoutBraces)) {}
SampleStore::~SampleStore() { close(); }

void SampleStore::close()
{
    if (!database.isValid()) return;
    database.close();
    database = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}

bool SampleStore::open(const QString &path, QString *error)
{
    close();
    if (path.isEmpty() || !QSqlDatabase::isDriverAvailable("QSQLITE")) {
        *error = QStringLiteral("路径为空或缺少 QSQLITE 驱动插件。"); return false;
    }
    database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    database.setDatabaseName(path);
    database.setConnectOptions("QSQLITE_BUSY_TIMEOUT=100");
    if (!database.open()) { *error = database.lastError().text(); return false; }
    QSqlQuery query(database);
    if (!query.exec("CREATE TABLE IF NOT EXISTS samples (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "time_ms INTEGER NOT NULL, channel TEXT NOT NULL, value REAL NOT NULL)" )
        || !query.exec("CREATE INDEX IF NOT EXISTS samples_channel_time ON samples(channel,time_ms)")) {
        *error = query.lastError().text(); return false;
    }
    return true;
}

bool SampleStore::validate(const SampleRecord &record, QString *error) const
{
    if (record.channel.trimmed().isEmpty() || record.channel.size() > 80 || record.timeMs < 0
        || !std::isfinite(record.value) || record.value < 0 || record.value > 100) {
        *error = QStringLiteral("通道须为 1～80 个字符，时间非负，数值须在 0～100。"); return false;
    }
    return true;
}

bool SampleStore::insertBatch(const QList<SampleRecord> &records, QString *error)
{
    error->clear();
    if (!database.isOpen() || records.isEmpty() || records.size() > 1000) {
        *error = QStringLiteral("数据库未打开或批量数量不在 1～1000。"); return false;
    }
    if (!database.transaction()) { *error = database.lastError().text(); return false; }
    QSqlQuery query(database);
    bool ok = query.prepare("INSERT INTO samples(time_ms,channel,value) VALUES(:time,:channel,:value)");
    for (const auto &record : records) {
        if (!ok || !validate(record, error)) { ok = false; break; }
        query.bindValue(":time", record.timeMs);
        query.bindValue(":channel", record.channel);
        query.bindValue(":value", record.value);
        if (!query.exec()) { ok = false; break; }
    }
    if (!ok) {
        if (error->isEmpty()) *error = query.lastError().text();
        if (!database.rollback()) *error += QStringLiteral("；回滚失败：") + database.lastError().text();
        return false;
    }
    if (!database.commit()) {
        *error = database.lastError().text();
        if (!database.rollback()) *error += QStringLiteral("；回滚失败：") + database.lastError().text();
        return false;
    }
    return true;
}

bool SampleStore::fetch(const QString &channel, qint64 from, qint64 to, int limit, int offset,
    QList<SampleRecord> *records, QString *error) const
{
    if (!database.isOpen() || limit < 1 || limit > 1000 || offset < 0 || from > to) {
        *error = QStringLiteral("数据库未打开或查询范围无效。"); return false;
    }
    QSqlQuery query(database);
    if (!query.prepare("SELECT id,time_ms,channel,value FROM samples WHERE (:all_channels=1 OR channel=:channel)"
                       " AND time_ms>=:from AND time_ms<=:to ORDER BY time_ms DESC,id DESC LIMIT :limit OFFSET :offset")) {
        *error = query.lastError().text(); return false;
    }
    query.bindValue(":all_channels", channel.isEmpty() ? 1 : 0);
    query.bindValue(":channel", channel);
    query.bindValue(":from", from); query.bindValue(":to", to);
    query.bindValue(":limit", limit); query.bindValue(":offset", offset);
    if (!query.exec()) { *error = query.lastError().text(); return false; }
    QList<SampleRecord> result;
    while (query.next()) {
        SampleRecord record;
        record.id = query.value(0).toLongLong(); record.timeMs = query.value(1).toLongLong();
        record.channel = query.value(2).toString(); record.value = query.value(3).toDouble();
        result.append(record);
    }
    if (query.lastError().isValid()) { *error = query.lastError().text(); return false; }
    *records = result;
    return true;
}

HistoryDemo::HistoryDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("11 历史查询：每页 50 条；批量插入 100 条使用一个事务；仅导出当前页。"), this));
    auto *form = new QFormLayout;
    channel = new QLineEdit(this);
    channel->setMaxLength(80);
    channel->setPlaceholderText(tr("空表示全部，非空精确匹配"));
    from = new QDateTimeEdit(QDateTime::currentDateTime().addDays(-1), this);
    to = new QDateTimeEdit(QDateTime::currentDateTime().addDays(1), this);
    for (auto *edit : {from, to}) { edit->setDisplayFormat("yyyy-MM-dd HH:mm:ss"); edit->setCalendarPopup(true); }
    form->addRow(tr("通道"), channel);
    form->addRow(tr("起始"), from); form->addRow(tr("结束"), to);
    layout->addLayout(form);
    auto *row = new QHBoxLayout;
    auto *open = new QPushButton(tr("打开数据库"), this);
    auto *batch = new QPushButton(tr("插入 100 条"), this);
    auto *query = new QPushButton(tr("查询"), this);
    auto *previous = new QPushButton(tr("上一页"), this);
    auto *next = new QPushButton(tr("下一页"), this);
    auto *exportButton = new QPushButton(tr("导出当前页"), this);
    for (auto *button : {open, batch, query, previous, next, exportButton}) row->addWidget(button);
    layout->addLayout(row);
    model = new QStandardItemModel(0, 4, this);
    model->setHorizontalHeaderLabels({tr("ID"), tr("时间"), tr("通道"), tr("数值")});
    auto *table = new QTableView(this);
    table->setModel(model); table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(table, 1);
    status = new QLabel(tr("未打开数据库；与练习 10 共用 samples.sqlite。"), this);
    status->setWordWrap(true); layout->addWidget(status);
    connect(open, &QPushButton::clicked, this, [this] {
        QString error; ready = store.open(dataPath("samples.sqlite"), &error);
        page = 0; if (ready) queryPage(); else status->setText(error);
    });
    connect(batch, &QPushButton::clicked, this, [this] {
        if (!ready) { status->setText(tr("请先打开数据库。")); return; }
        QList<SampleRecord> records;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (int i = 0; i < 100; ++i) {
            SampleRecord record; record.timeMs = now - i * 1000;
            record.channel = QStringLiteral("CH%1").arg(i % 3 + 1); record.value = i;
            records.append(record);
        }
        QString error;
        if (store.insertBatch(records, &error)) { page = 0; queryPage(); } else status->setText(error);
    });
    connect(query, &QPushButton::clicked, this, [this] { page = 0; queryPage(); });
    connect(previous, &QPushButton::clicked, this, [this] { if (page > 0) --page; queryPage(); });
    connect(next, &QPushButton::clicked, this, [this] {
        if (model->rowCount() == 50 && page < 1000000) ++page;
        queryPage();
    });
    // 改变条件时清零页码；下一次翻页或查询都从新的范围开始。
    connect(channel, &QLineEdit::textChanged, this, [this] { page = 0; });
    connect(from, &QDateTimeEdit::dateTimeChanged, this, [this] { page = 0; });
    connect(to, &QDateTimeEdit::dateTimeChanged, this, [this] { page = 0; });
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("导出当前页"), QString(), tr("CSV (*.csv)"));
        if (path.isEmpty()) return;
        QString error; status->setText(exportCsv(path, model, &error) ? tr("当前页已导出。") : error);
    });
}

void HistoryDemo::queryPage()
{
    if (!ready) { status->setText(tr("请先打开数据库。")); return; }
    QList<SampleRecord> records;
    QString error;
    if (!store.fetch(channel->text(), from->dateTime().toMSecsSinceEpoch(), to->dateTime().toMSecsSinceEpoch(),
        50, page * 50, &records, &error)) { status->setText(error); return; }
    model->removeRows(0, model->rowCount());
    for (const auto &record : records)
        model->appendRow({new QStandardItem(QString::number(record.id)),
            new QStandardItem(QDateTime::fromMSecsSinceEpoch(record.timeMs).toString(Qt::ISODateWithMs)),
            new QStandardItem(record.channel), new QStandardItem(QString::number(record.value))});
    status->setText(tr("第 %1 页，本页 %2 条；时间存为毫秒时间戳，界面使用本地时间。").arg(page + 1).arg(records.size()));
}
```

## Qt 官方文档

- [qsqldatabase](https://doc.qt.io/qt-6/qsqldatabase.html)
