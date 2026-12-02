#include "acquisitiondemo.h"
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardItemModel>
#include <QTableView>
#include <QTcpSocket>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <limits>
#include <QAbstractItemModel>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <QPainter>
#include <QPainterPath>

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

CurveCanvas::CurveCanvas(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(300, 220);
    setObjectName("curveCanvas");
}

void CurveCanvas::appendValue(double value)
{
    if (!std::isfinite(value)) return;
    if (values.size() == 300) values.remove(0);
    values.append(qBound(0.0, value, 100.0));
    update();
}

void CurveCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), Qt::white);
    const QRectF plot = QRectF(rect()).adjusted(45, 20, -20, -35);
    for (int i = 0; i <= 5; ++i) {
        const qreal y = plot.bottom() - plot.height() * i / 5.0;
        painter.setPen(QColor(220, 225, 230));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(Qt::black);
        painter.drawText(QRectF(0, y - 10, 38, 20), Qt::AlignRight | Qt::AlignVCenter, QString::number(i * 20));
    }
    painter.drawRect(plot);
    painter.drawText(QRectF(plot.left(), plot.bottom() + 5, plot.width(), 25), Qt::AlignCenter, tr("最近 300 点（固定横轴容量）"));
    QPainterPath line;
    for (int i = 0; i < values.size(); ++i) {
        const QPointF point(plot.left() + plot.width() * i / 299.0,
            plot.bottom() - values[i] * plot.height() / 100.0);
        if (i == 0) line.moveTo(point); else line.lineTo(point);
    }
    painter.save();
    painter.setClipRect(plot);
    painter.setPen(QPen(QColor(20, 120, 190), 2));
    painter.drawPath(line);
    painter.restore();
}

AcquisitionDemo::AcquisitionDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("14 采集上位机：模拟或 TCP JSON 行输入 → 表格与曲线 → SQLite；一秒提交一批。"), this));
    auto *inputs = new QHBoxLayout;
    source = new QComboBox(this); source->addItems({tr("本地模拟"), tr("TCP 客户端")});
    host = new QLineEdit(QStringLiteral("127.0.0.1"), this);
    port = new QSpinBox(this); port->setRange(1, 65535); port->setValue(5000);
    inputs->addWidget(source); inputs->addWidget(host); inputs->addWidget(port);
    layout->addLayout(inputs);
    auto *row = new QHBoxLayout;
    auto *startButton = new QPushButton(tr("开始采集"), this);
    auto *stop = new QPushButton(tr("停止并保存 / 重试"), this);
    auto *history = new QPushButton(tr("最近 200 条历史"), this);
    auto *exportButton = new QPushButton(tr("导出当前表格"), this);
    for (auto *button : {startButton, stop, history, exportButton}) row->addWidget(button);
    layout->addLayout(row);
    auto *splitter = new QSplitter(Qt::Vertical, this);
    curve = new CurveCanvas(splitter);
    auto *table = new QTableView(splitter);
    model = new QStandardItemModel(0, 3, this);
    model->setHorizontalHeaderLabels({tr("时间"), tr("通道"), tr("数值")});
    table->setModel(model); table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    splitter->addWidget(curve); splitter->addWidget(table); layout->addWidget(splitter, 1);
    status = new QLabel(tr("尚未采集。TCP 格式：{\"channel\":\"CH1\",\"value\":42.5} 加换行。"), this);
    status->setWordWrap(true); layout->addWidget(status);
    sampleTimer = new QTimer(this); sampleTimer->setInterval(100);
    flushTimer = new QTimer(this); flushTimer->setInterval(1000);
    connectTimer = new QTimer(this); connectTimer->setSingleShot(true); connectTimer->setInterval(3000);
    socket = new QTcpSocket(this); socket->setReadBufferSize(128 * 1024);
    connect(startButton, &QPushButton::clicked, this, &AcquisitionDemo::start);
    connect(stop, &QPushButton::clicked, this, [this] { finish(); });
    connect(history, &QPushButton::clicked, this, &AcquisitionDemo::showHistory);
    connect(sampleTimer, &QTimer::timeout, this, [this] {
        phase += 0.1; acceptSample("CH1", QDateTime::currentMSecsSinceEpoch(), 50 + std::sin(phase) * 35);
    });
    connect(flushTimer, &QTimer::timeout, this, [this] { if (!flush()) pause(); });
    connect(connectTimer, &QTimer::timeout, this, [this] { pause(); status->setText(tr("TCP 连接超时。")); });
    connect(socket, &QTcpSocket::connected, this, [this] { connectTimer->stop(); status->setText(tr("TCP 已连接，等待采样。")); });
    connect(socket, &QTcpSocket::readyRead, this, &AcquisitionDemo::receive);
    connect(socket, &QTcpSocket::disconnected, this, [this] { if (running) finish(); });
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(socket, &QAbstractSocket::errorOccurred, this, [this] { const QString error = socket->errorString(); finish(); status->setText(error); });
#else
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this, [this] { const QString error = socket->errorString(); finish(); status->setText(error); });
#endif
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("导出表格"), QString(), tr("CSV (*.csv)"));
        if (path.isEmpty()) return;
        QString error; status->setText(exportCsv(path, model, &error) ? tr("已导出当前表格。") : error);
    });
}

AcquisitionDemo::~AcquisitionDemo()
{
    socket->disconnect(this);
    pause();
    flush();
}

void AcquisitionDemo::start()
{
    if (running) return;
    QString error;
    if (!ready) ready = store.open(dataPath("acquisition.sqlite"), &error);
    if (!ready) { status->setText(error); return; }
    if (!pending.isEmpty() && !flush()) return;
    running = true; source->setEnabled(false); host->setEnabled(false); port->setEnabled(false);
    flushTimer->start();
    if (source->currentIndex() == 0) { sampleTimer->start(); status->setText(tr("正在模拟采集。")); }
    else { decoder.clear(); socket->connectToHost(host->text(), quint16(port->value())); connectTimer->start(); }
}

void AcquisitionDemo::pause()
{
    running = false;
    sampleTimer->stop(); flushTimer->stop(); connectTimer->stop();
    socket->abort(); decoder.clear();
    source->setEnabled(true); host->setEnabled(true); port->setEnabled(true);
}

bool AcquisitionDemo::finish()
{
    pause();
    if (!flush()) return false;
    status->setText(tr("已停止，待写数据全部提交。"));
    return true;
}

bool AcquisitionDemo::acceptSample(const QString &channel, qint64 time, double value)
{
    if (channel.trimmed().isEmpty() || channel.size() > 80 || time < 0
        || !std::isfinite(value) || value < 0 || value > 100) {
        pause(); status->setText(tr("采样字段无效，已停止；待写数据仍保留。")); return false;
    }
    if (pending.size() >= 1000) { pause(); status->setText(tr("待写队列已满，请先重试保存。")); return false; }
    SampleRecord record; record.channel = channel; record.timeMs = time; record.value = value;
    pending.append(record);
    curve->appendValue(value);
    if (model->rowCount() >= 300) model->removeRow(0);
    model->appendRow({new QStandardItem(QDateTime::fromMSecsSinceEpoch(time).toString(Qt::ISODateWithMs)),
        new QStandardItem(channel), new QStandardItem(QString::number(value, 'f', 2))});
    status->setText(tr("当前 %1，显示 %2 条，待写 %3 条。").arg(value, 0, 'f', 2).arg(model->rowCount()).arg(pending.size()));
    return true;
}

bool AcquisitionDemo::flush()
{
    if (pending.isEmpty()) return true;
    QString error;
    if (!store.insertBatch(pending, &error)) { status->setText(tr("写入失败，保留 %1 条待重试：%2").arg(pending.size()).arg(error)); return false; }
    pending.clear();
    return true;
}

void AcquisitionDemo::receive()
{
    while (running && socket->bytesAvailable() > 0) {
        QList<QJsonObject> objects;
        QString error;
        if (!decoder.feed(socket->read(65536), &objects, &error)) { pause(); status->setText(error); return; }
        for (const auto &object : objects) {
            if (!object.value("channel").isString() || !object.value("value").isDouble()
                || !acceptSample(object.value("channel").toString(), QDateTime::currentMSecsSinceEpoch(), object.value("value").toDouble())) {
                pause(); status->setText(tr("TCP 采样须包含有效 channel 和 0～100 的 value，已停止。")); return;
            }
        }
    }
}

void AcquisitionDemo::showHistory()
{
    if (!finish()) return;
    QString error;
    if (!ready) ready = store.open(dataPath("acquisition.sqlite"), &error);
    if (!ready) { status->setText(error); return; }
    QList<SampleRecord> records;
    if (!store.fetch(QString(), 0, std::numeric_limits<qint64>::max(), 200, 0, &records, &error)) { status->setText(error); return; }
    model->removeRows(0, model->rowCount());
    for (const auto &record : records)
        model->appendRow({new QStandardItem(QDateTime::fromMSecsSinceEpoch(record.timeMs).toString(Qt::ISODateWithMs)),
            new QStandardItem(record.channel), new QStandardItem(QString::number(record.value))});
    status->setText(tr("已停止采集，表格显示最近 %1 条；曲线保留此前实时数据。").arg(records.size()));
}

void AcquisitionDemo::closeEvent(QCloseEvent *event)
{
    if (finish())
        event->accept();
    else
        event->ignore();
}
