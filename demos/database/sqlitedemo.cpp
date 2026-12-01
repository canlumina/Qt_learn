#include "sqlitedemo.h"
#include "common/demohelpers.h"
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
        ready = store.open(DemoHelpers::dataPath("samples.sqlite"), &error);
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
    status->setText(tr("最近 %1 条；数据库：%2").arg(records.size()).arg(DemoHelpers::dataPath("samples.sqlite")));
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
