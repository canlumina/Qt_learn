# 11-history：历史数据分页与批量事务

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

在记录管理基础上练习批量插入、条件查询、稳定分页和导出当前页。

**Qt 模块**：Sql / Widgets / QSQLITE 插件

**常用 API**：QSqlDatabase::transaction / commit / rollback、绑定 LIMIT/OFFSET、QDateTimeEdit、索引。

## 数据流

100 条模拟记录 → 单事务插入 → 通道及时间条件 → LIMIT/OFFSET 每页 50 条 → 当前页 CSV。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 11-history
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![历史数据分页与批量事务 默认界面](images/11-history.png)

## 操作与检查

1. 打开数据库，点击插入 100 条。

2. 查询全部通道，再选择 CH1 和一个时间范围。

3. 上一页、下一页，观察每页最多 50 条及稳定时间、ID 排序。

4. 导出当前页；同时打开练习 10，刷新观察共享数据库的变化。


## 限制与错误处理

时间闭区间，通道非空时精确匹配；修改筛选条件后先点击查询再翻页。OFFSET 适合小数据学习，数据很大时需要游标分页。未自动清理磁盘历史。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 比较通道时间索引与无索引的执行计划。

- 改用时间和 ID 作为游标分页，并加后台查询取消。


## 完整源码

### historydemo.h

[打开源码](../../demos/database/historydemo.h)

```cpp
#ifndef HISTORYDEMO_H
#define HISTORYDEMO_H
#include <QWidget>
#include "common/samplestore.h"
class QLineEdit;
class QDateTimeEdit;
class QStandardItemModel;
class QLabel;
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

[打开源码](../../demos/database/historydemo.cpp)

```cpp
#include "historydemo.h"
#include "common/demohelpers.h"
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
        QString error; ready = store.open(DemoHelpers::dataPath("samples.sqlite"), &error);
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
        QString error; status->setText(DemoHelpers::exportCsv(path, model, &error) ? tr("当前页已导出。") : error);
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

## 本项目复用的代码

- [common/samplestore.h](../../advanced/common/samplestore.h)

- [common/samplestore.cpp](../../advanced/common/samplestore.cpp)

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qsqldatabase.html)
