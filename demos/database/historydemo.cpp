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
