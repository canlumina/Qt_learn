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
