# 14-acquisition：综合数据采集上位机

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

把模拟或 TCP 数据、表格、曲线、批量落库、历史回放与导出组合成可运行项目。

**Qt 模块**：Network / Sql / Widgets / QSQLITE 插件

**常用 API**：复用 CurveCanvas、JsonLineDecoder、SampleStore 和 DemoHelpers；状态控制、定时批量提交和错误恢复。

## 数据流

模拟定时器或 TCP JSON 行 → 字段验证 → 最近 300 条表格与曲线 → 最多 1000 条待写队列 → 一秒 SQLite 事务 → 历史查询及 CSV。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 14-acquisition
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![综合数据采集上位机 默认界面](images/14-acquisition.png)

## 操作与检查

1. 选择本地模拟开始，观察表格、曲线和待写数量。

2. 停止并保存，查询最近 200 条，再导出表格。

3. 重启程序查询历史，确认文件持久化。

4. TCP 模式可配合 advanced/tools/sample_server.py：启动脚本后填写其端口并开始；每行格式为 {"channel":"CH1","value":42.5}。


## 限制与错误处理

这是小数据教学实现：GUI 线程执行有界数据库批次，忙等待限制 100 ms；磁盘数据不自动清理。写入失败保留待写队列，停止并保存可重试；正常关闭前要求提交成功。强制终止仍可能丢失尚未提交的内存队列。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 将数据库写入迁到专属 worker 线程，定义有界队列和退出确认。

- 扩展多通道独立曲线、报警阈值、配置恢复和按条件历史检索。


## 完整源码

### acquisitiondemo.h

[打开源码](../../demos/projects/acquisitiondemo.h)

```cpp
#ifndef ACQUISITIONDEMO_H
#define ACQUISITIONDEMO_H
#include <QWidget>
#include "common/samplestore.h"
#include "common/lineprotocol.h"
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTimer;
class QTcpSocket;
class QStandardItemModel;
class CurveCanvas;
class QLabel;
/** @brief 综合项目：模拟或 TCP 采样，实时显示，事务入库，历史查询与 CSV 导出。 */
class AcquisitionDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建综合页面；parent 管理控件；无返回值，不自动连接、采样或写入。 */
    explicit AcquisitionDemo(QWidget *parent = nullptr);
    /** @brief 关闭定时任务和网络回调，再尝试提交待写数据；无参数、无返回值，正常关闭前须先调用 finish。 */
    ~AcquisitionDemo() override;
    /** @brief 停止采样并刷新待写队列；成功返回 true，失败保留队列供重试，供浏览器关闭前调用。 */
    bool finish();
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

[打开源码](../../demos/projects/acquisitiondemo.cpp)

```cpp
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
```

## 本项目复用的代码

- [common/samplestore.h](../../advanced/common/samplestore.h)

- [common/samplestore.cpp](../../advanced/common/samplestore.cpp)

- [common/lineprotocol.h](../../advanced/common/lineprotocol.h)

- [common/lineprotocol.cpp](../../advanced/common/lineprotocol.cpp)

- [demos/painting/livecurvedemo.h](../../demos/painting/livecurvedemo.h)

- [demos/painting/livecurvedemo.cpp](../../demos/painting/livecurvedemo.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qtnetwork-programming.html)

- [Qt 官方文档 2](https://doc.qt.io/qt-6/threads-qobject.html)
