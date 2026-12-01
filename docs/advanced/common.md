# 进阶项目共享辅助代码

[返回项目索引](README.md)

这些辅助类单独拆出是为了让项目使用同一套规则：UTF-8 文件与 CSV、JSON 行重组、SQLite 连接和事务。不要求初学时一次掌握全部代码；先阅读当前项目使用的部分。

- `demohelpers`：应用数据目录、大小限制、UTF-8 校验、QSaveFile 和 CSV 引用。
- `lineprotocol`：处理 TCP 分段和多帧，单帧上限 64 KiB；网络接收每次最多读取 64 KiB。
- `samplestore`：唯一命名连接、绑定输入、批量事务、分页和错误处理；所有操作在创建线程执行。

## demohelpers.cpp

```cpp
#include "demohelpers.h"
#include <QAbstractItemModel>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringDecoder>
#else
#include <QTextCodec>
#endif

QString DemoHelpers::dataPath(const QString &name)
{
    // 测试和截图通过环境变量隔离数据，正常运行写入应用数据目录。
    QString directory = qEnvironmentVariable("LEARN_ADVANCED_DATA_DIR");
    if (directory.isEmpty())
        directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return QString();
    return QDir(directory).absoluteFilePath(name);
}

bool DemoHelpers::readUtf8(const QString &path, QString *text, QString *error, qint64 limit)
{
    // 本页只读取普通文件，避免在 GUI 线程打开设备或等待命名管道数据。
    if (!QFileInfo(path).isFile()) {
        *error = QStringLiteral("请选择已存在的普通文本文件。");
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    if (limit < 0 || file.size() > limit) {
        *error = QStringLiteral("文件超过本示例的大小限制。");
        return false;
    }
    QByteArray bytes = file.read(limit + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > limit) {
        *error = QStringLiteral("读取失败或文件在读取期间超过大小限制。");
        return false;
    }
    if (bytes.startsWith("\xEF\xBB\xBF"))
        bytes.remove(0, 3);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // 整个文件一次解码；Stateless 也将文件末尾不完整的 UTF-8 序列视为错误。
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder.decode(bytes);
    const bool invalid = decoder.hasError();
#else
    QTextCodec::ConverterState state;
    const QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    const bool invalid = state.invalidChars != 0 || state.remainingChars != 0;
#endif
    if (invalid || decoded.contains(QChar::Null)) {
        *error = QStringLiteral("只接受有效 UTF-8 文本，不接受含 NUL 的二进制文件。");
        return false;
    }
    *text = decoded;
    return true;
}

bool DemoHelpers::writeUtf8(const QString &path, const QString &text, QString *error)
{
    QSaveFile file(path);
    const QByteArray bytes = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}

bool DemoHelpers::exportCsv(const QString &path, const QAbstractItemModel *model, QString *error)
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
```

## demohelpers.h

```cpp
#ifndef ADVANCED_DEMOHELPERS_H
#define ADVANCED_DEMOHELPERS_H

#include <QString>
class QAbstractItemModel;

namespace DemoHelpers {
/** @brief 获取学习数据路径并创建父目录；name 为文件名；返回绝对路径，失败返回空串；仅在 GUI 线程调用。 */
QString dataPath(const QString &name);
/** @brief 有界读取 UTF-8 文本；path 为文件路径，text/error 接收结果；成功返回 true；不修改原文件。 */
bool readUtf8(const QString &path, QString *text, QString *error, qint64 limit = 2 * 1024 * 1024);
/** @brief 原子写入 UTF-8；path/text 为目标和正文，error 接收失败原因；成功返回 true；不启用直接覆盖回退。 */
bool writeUtf8(const QString &path, const QString &text, QString *error);
/** @brief 导出模型当前顺序的全部行列为带引用的 CSV；失败通过 error 返回；不改变模型。 */
bool exportCsv(const QString &path, const QAbstractItemModel *model, QString *error);
}
#endif
```

## lineprotocol.cpp

```cpp
#include "lineprotocol.h"
#include <QJsonDocument>
#include <QJsonParseError>

bool JsonLineDecoder::feed(const QByteArray &bytes, QList<QJsonObject> *objects, QString *error)
{
    // 调用方每批最多读取 64 KiB，缓冲最多保留一个未完成帧。
    if (bytes.size() > 65536) {
        *error = QStringLiteral("单次输入超过 64 KiB。"); clear(); return false;
    }
    pending += bytes;
    int newline;
    while ((newline = pending.indexOf('\n')) >= 0) {
        if (newline > 65536) { *error = QStringLiteral("消息超过 64 KiB。"); clear(); return false; }
        const QByteArray line = pending.left(newline);
        pending.remove(0, newline + 1);
        QJsonParseError parse;
        const auto document = QJsonDocument::fromJson(line, &parse);
        if (parse.error != QJsonParseError::NoError || !document.isObject()) {
            *error = QStringLiteral("消息必须是每行一个 JSON 对象。"); clear(); return false;
        }
        objects->append(document.object());
    }
    if (pending.size() > 65536) { *error = QStringLiteral("未完成消息超过 64 KiB。"); clear(); return false; }
    return true;
}

void JsonLineDecoder::clear()
{
    pending.clear();
}
```

## lineprotocol.h

```cpp
#ifndef LINEPROTOCOL_H
#define LINEPROTOCOL_H
#include <QByteArray>
#include <QJsonObject>
#include <QList>
/** @brief 每行一个 UTF-8 JSON 对象；处理 TCP 拆分和合并，并限制单帧 64 KiB。 */
class JsonLineDecoder {
public:
    /** @brief 追加 bytes 并返回完整对象到 objects；error 接收错误；成功返回 true，失败清空缓冲。 */
    bool feed(const QByteArray &bytes, QList<QJsonObject> *objects, QString *error);
    /** @brief 清空未完成帧；无参数、无返回值，断线或新连接前调用。 */
    void clear();
private:
    QByteArray pending;
};
#endif
```

## samplestore.cpp

```cpp
#include "samplestore.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <cmath>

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
```

## samplestore.h

```cpp
#ifndef SAMPLESTORE_H
#define SAMPLESTORE_H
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
#endif
```
