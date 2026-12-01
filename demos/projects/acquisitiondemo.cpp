#include "acquisitiondemo.h"
#include "common/demohelpers.h"
#include "demos/painting/livecurvedemo.h"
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
        QString error; status->setText(DemoHelpers::exportCsv(path, model, &error) ? tr("已导出当前表格。") : error);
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
    if (!ready) ready = store.open(DemoHelpers::dataPath("acquisition.sqlite"), &error);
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
    if (!ready) ready = store.open(DemoHelpers::dataPath("acquisition.sqlite"), &error);
    if (!ready) { status->setText(error); return; }
    QList<SampleRecord> records;
    if (!store.fetch(QString(), 0, std::numeric_limits<qint64>::max(), 200, 0, &records, &error)) { status->setText(error); return; }
    model->removeRows(0, model->rowCount());
    for (const auto &record : records)
        model->appendRow({new QStandardItem(QDateTime::fromMSecsSinceEpoch(record.timeMs).toString(Qt::ISODateWithMs)),
            new QStandardItem(record.channel), new QStandardItem(QString::number(record.value))});
    status->setText(tr("已停止采集，表格显示最近 %1 条；曲线保留此前实时数据。").arg(records.size()));
}
