# 10-sqlite SQLite 记录增删改查

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

使用 Qt Sql 操作 SQLite 3，理解参数绑定、主键及连接生命周期。

使用的 Qt 模块为 Sql / Widgets / QSQLITE 插件

常用 API 包括 QSqlDatabase、QSqlQuery::prepare / bindValue、事务、lastError、命名连接。

## 数据流

打开独立文件 → 建表与索引 → 用户输入绑定 SQL 参数 → 写入事务 → 查询最近 100 条 → 表格展示。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/database/10-sqlite -B build/advanced/10-sqlite/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/10-sqlite/build
./build/advanced/10-sqlite/build/sqlitedemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/database/10-sqlite/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![SQLite 记录增删改查启动界面](../images/10-sqlite.png)

## 操作与检查

1. 打开学习数据库，新增几条不同通道和值。
2. 通道中输入单引号，如 CH'1，确认能够正确保存。
3. 选中记录后修改表单并点击更新，再删除一条。
4. 重启并打开数据库，确认剩余记录仍在；删除操作仅针对学习数据库。

## 限制与错误处理

只显示最近 100 条，数值 0～100，通道 1～80 字符；写入默认 samples.sqlite，与历史查询共用文件。连接仅在创建线程使用，未引入后台 SQL 任务。

## 继续练习

- 增加表结构版本管理。
- 使用 QSqlQueryModel 或自定义模型替代表格缓存。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/database/10-sqlite/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(sqlitedemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(sqlitedemo
    main.cpp
    sqlitedemo.h
    sqlitedemo.cpp
)
target_compile_features(sqlitedemo PRIVATE cxx_std_17)
target_link_libraries(sqlitedemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)
```

### main.cpp

[打开文件](../../../examples/advanced/database/10-sqlite/main.cpp)

```cpp
#include "sqlitedemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动SQLite 记录增删改查，也可捕获实际启动界面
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

    SqliteDemo window;
    window.setWindowTitle(QStringLiteral("SQLite 记录增删改查"));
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

### sqlitedemo.h

[打开文件](../../../examples/advanced/database/10-sqlite/sqlitedemo.h)

```cpp
#ifndef SQLITEDEMO_H
#define SQLITEDEMO_H
#include <QWidget>
class QLineEdit;
class QDoubleSpinBox;
class QLabel;
class QTableView;
class QStandardItemModel;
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
    /** @brief 更新已有 record.id；成功返回 true，记录不存在或参数无效返回 false。 */
    bool update(const SampleRecord &record, QString *error);
    /** @brief 按 id 删除一条记录；成功返回 true，未找到或执行失败返回 false。 */
    bool remove(qint64 id, QString *error);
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

/** @brief 通过参数绑定学习本地 SQLite 增删改查。 */
class SqliteDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建数据库表单；parent 管理子对象；无返回值，点击打开后才创建文件。 */
    explicit SqliteDemo(QWidget *parent = nullptr);
private:
    /** @brief 查询最近 100 条并刷新表格；无参数、无返回值，查询失败保留错误提示。 */
    void refresh();
    /** @brief 获取选中记录；record 接收数据；选中有效返回 true，不修改数据库。 */
    bool selected(SampleRecord *record);
    SampleStore store;
    QLineEdit *channel;
    QDoubleSpinBox *value;
    QLabel *status;
    QTableView *table;
    QStandardItemModel *model;
    bool ready = false;
};
#endif
```

### sqlitedemo.cpp

[打开文件](../../../examples/advanced/database/10-sqlite/sqlitedemo.cpp)

```cpp
#include "sqlitedemo.h"
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>
#include <limits>
#include <QDir>
#include <QStandardPaths>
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

bool SampleStore::update(const SampleRecord &record, QString *error)
{
    if (!validate(record, error)) return false;
    QSqlQuery query(database);
    if (!query.prepare("UPDATE samples SET time_ms=:time,channel=:channel,value=:value WHERE id=:id")) {
        *error = query.lastError().text(); return false;
    }
    query.bindValue(":time", record.timeMs);
    query.bindValue(":channel", record.channel);
    query.bindValue(":value", record.value);
    query.bindValue(":id", record.id);
    if (!query.exec() || query.numRowsAffected() != 1) {
        *error = query.lastError().isValid() ? query.lastError().text() : QStringLiteral("记录已不存在，请刷新。"); return false;
    }
    return true;
}

bool SampleStore::remove(qint64 id, QString *error)
{
    QSqlQuery query(database);
    if (!query.prepare("DELETE FROM samples WHERE id=:id")) { *error = query.lastError().text(); return false; }
    query.bindValue(":id", id);
    if (!query.exec() || query.numRowsAffected() != 1) {
        *error = query.lastError().isValid() ? query.lastError().text() : QStringLiteral("记录已不存在，请刷新。"); return false;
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

SqliteDemo::SqliteDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("10 SQLite：所有输入通过绑定参数写入；仅修改选择的 ID。"), this));
    auto *form = new QFormLayout;
    channel = new QLineEdit(QStringLiteral("CH1"), this);
    channel->setMaxLength(80);
    value = new QDoubleSpinBox(this);
    value->setRange(0, 100);
    value->setValue(42.5);
    form->addRow(tr("通道"), channel);
    form->addRow(tr("数值"), value);
    layout->addLayout(form);
    auto *row = new QHBoxLayout;
    auto *open = new QPushButton(tr("打开学习数据库"), this);
    auto *add = new QPushButton(tr("新增"), this);
    auto *edit = new QPushButton(tr("更新选中"), this);
    auto *remove = new QPushButton(tr("删除选中"), this);
    auto *reload = new QPushButton(tr("刷新"), this);
    for (auto *button : {open, add, edit, remove, reload}) row->addWidget(button);
    layout->addLayout(row);
    model = new QStandardItemModel(0, 4, this);
    model->setHorizontalHeaderLabels({tr("ID"), tr("时间"), tr("通道"), tr("数值")});
    table = new QTableView(this);
    table->setModel(model);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(table, 1);
    status = new QLabel(tr("未打开数据库；默认文件与历史查询练习共用 samples.sqlite。"), this);
    status->setWordWrap(true);
    layout->addWidget(status);
    connect(open, &QPushButton::clicked, this, [this] {
        QString error;
        ready = store.open(dataPath("samples.sqlite"), &error);
        if (ready) refresh(); else status->setText(error);
    });
    connect(add, &QPushButton::clicked, this, [this] {
        if (!ready) { status->setText(tr("请先打开数据库。")); return; }
        SampleRecord record;
        record.timeMs = QDateTime::currentMSecsSinceEpoch(); record.channel = channel->text(); record.value = value->value();
        QString error;
        if (store.insertBatch({record}, &error)) refresh(); else status->setText(error);
    });
    connect(edit, &QPushButton::clicked, this, [this] {
        SampleRecord record;
        if (!selected(&record)) return;
        record.channel = channel->text(); record.value = value->value();
        QString error;
        if (store.update(record, &error)) refresh(); else status->setText(error);
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        SampleRecord record;
        if (!selected(&record)) return;
        QString error;
        if (store.remove(record.id, &error)) refresh(); else status->setText(error);
    });
    connect(reload, &QPushButton::clicked, this, &SqliteDemo::refresh);
    connect(table, &QTableView::clicked, this, [this] {
        SampleRecord record;
        if (selected(&record)) { channel->setText(record.channel); value->setValue(record.value); }
    });
}

void SqliteDemo::refresh()
{
    if (!ready) { status->setText(tr("请先打开数据库。")); return; }
    QList<SampleRecord> records;
    QString error;
    if (!store.fetch(QString(), 0, std::numeric_limits<qint64>::max(), 100, 0, &records, &error)) { status->setText(error); return; }
    model->removeRows(0, model->rowCount());
    for (const auto &record : records) {
        auto *id = new QStandardItem(QString::number(record.id));
        id->setData(record.timeMs, Qt::UserRole);
        model->appendRow({id, new QStandardItem(QDateTime::fromMSecsSinceEpoch(record.timeMs).toString(Qt::ISODateWithMs)),
            new QStandardItem(record.channel), new QStandardItem(QString::number(record.value))});
    }
    status->setText(tr("最近 %1 条；数据库：%2").arg(records.size()).arg(dataPath("samples.sqlite")));
}

bool SqliteDemo::selected(SampleRecord *record)
{
    const int row = table->currentIndex().row();
    if (!ready || row < 0) { status->setText(tr("请打开数据库并选中一条记录。")); return false; }
    record->id = model->item(row, 0)->text().toLongLong();
    record->timeMs = model->item(row, 0)->data(Qt::UserRole).toLongLong();
    record->channel = model->item(row, 2)->text(); record->value = model->item(row, 3)->text().toDouble();
    return true;
}
```

## Qt 官方文档

- [sql-driver](https://doc.qt.io/qt-6/sql-driver.html)
- [qsqlquery](https://doc.qt.io/qt-6/qsqlquery.html)
