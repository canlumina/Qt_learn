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
