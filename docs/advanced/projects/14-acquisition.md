# 14-acquisition 综合数据采集上位机

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

把模拟或 TCP 数据、表格、曲线、批量落库、历史回放与导出组合成可运行项目。

使用的 Qt 模块为 Network / Sql / Widgets / QSQLITE 插件

常用 API 包括 QPainter、QTcpSocket、QSqlDatabase、QSaveFile，以及项目内的 CurveCanvas、JsonLineDecoder 和 SampleStore。

## 数据流

模拟定时器或 TCP JSON 行 → 字段验证 → 最近 300 条表格与曲线 → 最多 1000 条待写队列 → 一秒 SQLite 事务 → 历史查询及 CSV。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/projects/14-acquisition -B build/advanced/14-acquisition/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/14-acquisition/build
./build/advanced/14-acquisition/build/acquisitiondemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/projects/14-acquisition/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![综合数据采集上位机启动界面](../images/14-acquisition.png)

## 操作与检查

1. 选择本地模拟开始，观察表格、曲线和待写数量。
2. 停止并保存，查询最近 200 条，再导出表格。
3. 重启程序查询历史，确认文件持久化。
4. TCP 模式可在本项目目录运行 `python3 sample_server.py --port 5000 --split`，再在界面输入对应端口并开始采集。每行格式为 `{"channel":"CH1","value":42.5}`。

## 限制与错误处理

这是小数据教学实现：GUI 线程执行有界数据库批次，忙等待限制 100 ms；磁盘数据不自动清理。写入失败保留待写队列，停止并保存可重试；正常关闭前要求提交成功。强制终止仍可能丢失尚未提交的内存队列。

## 继续练习

- 将数据库写入迁到专属 worker 线程，定义有界队列和退出确认。
- 扩展多通道独立曲线、报警阈值、配置恢复和按条件历史检索。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/projects/14-acquisition/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(acquisitiondemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network Sql)

add_executable(acquisitiondemo
    main.cpp
    acquisitiondemo.h
    acquisitiondemo.cpp
)
target_compile_features(acquisitiondemo PRIVATE cxx_std_17)
target_link_libraries(acquisitiondemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::Sql
)
```

### main.cpp

[打开文件](../../../examples/advanced/projects/14-acquisition/main.cpp)

```cpp
#include "acquisitiondemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动综合数据采集上位机，也可捕获实际启动界面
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

    AcquisitionDemo window;
    window.setWindowTitle(QStringLiteral("综合数据采集上位机"));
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

### acquisitiondemo.h

[打开文件](../../../examples/advanced/projects/14-acquisition/acquisitiondemo.h)

```cpp
#ifndef ACQUISITIONDEMO_H
#define ACQUISITIONDEMO_H
#include <QWidget>
#include <QVector>
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTimer;
class QTcpSocket;
class QStandardItemModel;
class QLabel;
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

/** @brief 保存最近 300 点并绘制 0～100 数值曲线；由采集页面更新。 */
class CurveCanvas : public QWidget {
public:
    /** @brief 初始化有限容量曲线；parent 管理控件；无返回值。 */
    explicit CurveCanvas(QWidget *parent = nullptr);
    /** @brief 追加有效数值 value；超出 0～100 时钳位，非有限值忽略；无返回值，仅 GUI 线程。 */
    void appendValue(double value);
protected:
    /** @brief 根据缓存绘制坐标轴和曲线；event 由 Qt 提供；无返回值。 */
    void paintEvent(QPaintEvent *event) override;
private:
    QVector<double> values;
};

/** @brief 综合项目：模拟或 TCP 采样，实时显示，事务入库，历史查询与 CSV 导出。 */
class AcquisitionDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建综合页面；parent 管理控件；无返回值，不自动连接、采样或写入。 */
    explicit AcquisitionDemo(QWidget *parent = nullptr);
    /** @brief 关闭定时任务和网络回调，再尝试提交待写数据；无参数、无返回值，顶层窗口正常关闭时先执行 closeEvent。 */
    ~AcquisitionDemo() override;
    /** @brief 停止采样并刷新待写队列；成功返回 true，失败保留队列供重试，供停止按钮和关闭事件调用。 */
    bool finish();
protected:
    /** @brief 关闭顶层窗口前提交待写队列；event 为 Qt 关闭事件；无返回值，失败时保留窗口。 */
    void closeEvent(QCloseEvent *event) override;
private:
    /** @brief 开始模拟或 TCP 采样；无参数、无返回值，先打开独立的采集数据库。 */
    void start();
    /** @brief 检验并接收一条采样；channel/time/value 为输入；成功返回 true，队列满时暂停采集。 */
    bool acceptSample(const QString &channel, qint64 time, double value);
    /** @brief 将待写数据作为一个事务提交；成功返回 true，失败保留数据并报告原因。 */
    bool flush();
    /** @brief 停止定时器和网络，恢复输入权限；无参数、无返回值，不清空待写数据。 */
    void pause();
    /** @brief 解码 TCP JSON 行；无参数、无返回值，非法数据停止采集。 */
    void receive();
    /** @brief 查询采集数据库的最近 200 条并替换表格；无参数、无返回值，不导出或清空数据库。 */
    void showHistory();
    QComboBox *source;
    QLineEdit *host;
    QSpinBox *port;
    QTimer *sampleTimer;
    QTimer *flushTimer;
    QTimer *connectTimer;
    QTcpSocket *socket;
    QStandardItemModel *model;
    CurveCanvas *curve;
    QLabel *status;
    SampleStore store;
    QList<SampleRecord> pending;
    JsonLineDecoder decoder;
    bool ready = false;
    bool running = false;
    double phase = 0;
};
#endif
```

### acquisitiondemo.cpp

[打开文件](../../../examples/advanced/projects/14-acquisition/acquisitiondemo.cpp)

```cpp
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
```

### sample_server.py

[打开文件](../../../examples/advanced/projects/14-acquisition/sample_server.py)

```python
#!/usr/bin/env python3
"""本机采样数据源：给综合采集项目发送每行一个 JSON 对象，支持主动拆分发送。"""

import argparse
import json
import math
import socket
import time


def main():
    """解析监听地址、端口和采样参数；返回 0 成功、1 运行错误；一次连接后退出并释放 socket。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1", help="监听地址，默认仅本机")
    parser.add_argument("--port", type=int, default=0, help="0 自动分配，启动后打印实际端口")
    parser.add_argument("--count", type=int, default=100, help="发送点数，1～100000")
    parser.add_argument("--interval", type=float, default=0.1, help="间隔秒数，0.001～10")
    parser.add_argument("--split", action="store_true", help="每条消息拆成两次发送")
    args = parser.parse_args()
    if not 0 <= args.port <= 65535 or not 1 <= args.count <= 100000 or not 0.001 <= args.interval <= 10:
        parser.error("端口、数量或间隔超出范围")
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind((args.host, args.port))
            server.listen(1)
            server.settimeout(60)
            print(f"监听 {args.host}:{server.getsockname()[1]}，60 秒内等待一个客户端。", flush=True)
            connection, _ = server.accept()
            with connection:
                connection.settimeout(5)
                for index in range(args.count):
                    data = (json.dumps({"channel": "CH1", "value": round(50 + math.sin(index * 0.1) * 35, 2)}) + "\n").encode()
                    if args.split:
                        middle = len(data) // 2
                        connection.sendall(data[:middle])
                        time.sleep(0.005)
                        connection.sendall(data[middle:])
                    else:
                        connection.sendall(data)
                    time.sleep(args.interval)
        return 0
    except (OSError, KeyboardInterrupt) as error:
        print(f"采样服务结束：{error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
```

## Qt 官方文档

- [qtnetwork-programming](https://doc.qt.io/qt-6/qtnetwork-programming.html)
- [threads-qobject](https://doc.qt.io/qt-6/threads-qobject.html)
