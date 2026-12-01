# 10-sqlite：SQLite 记录增删改查

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

使用 Qt Sql 操作 SQLite 3，理解参数绑定、主键及连接生命周期。

**Qt 模块**：Sql / Widgets / QSQLITE 插件

**常用 API**：QSqlDatabase、QSqlQuery::prepare / bindValue、事务、lastError、命名连接。

## 数据流

打开独立文件 → 建表与索引 → 用户输入绑定 SQL 参数 → 写入事务 → 查询最近 100 条 → 表格展示。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 10-sqlite
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![SQLite 记录增删改查 默认界面](images/10-sqlite.png)

## 操作与检查

1. 打开学习数据库，新增几条不同通道和值。

2. 通道中输入单引号，如 CH'1，确认能够正确保存。

3. 选中记录后修改表单并点击更新，再删除一条。

4. 重启并打开数据库，确认剩余记录仍在；删除操作仅针对学习数据库。


## 限制与错误处理

只显示最近 100 条，数值 0～100，通道 1～80 字符；写入默认 samples.sqlite，与历史查询共用文件。连接仅在创建线程使用，未引入后台 SQL 任务。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 增加表结构版本管理。

- 使用 QSqlQueryModel 或自定义模型替代表格缓存。


## 完整源码

### sqlitedemo.h

[打开源码](../../demos/database/sqlitedemo.h)

```cpp
#ifndef SQLITEDEMO_H
#define SQLITEDEMO_H
#include <QWidget>
#include "common/samplestore.h"
class QLineEdit;
class QDoubleSpinBox;
class QLabel;
class QTableView;
class QStandardItemModel;
/** @brief 通过参数绑定学习本地 SQLite 增删改查。 */
class SqliteDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建数据库表单；parent 管理子对象；无返回值，点击打开后才创建文件。 */
    explicit SqliteDemo(QWidget *parent = nullptr);
private:
    /** @brief 查询最近 100 条并刷新表格；无参数、无返回值，查询失败保留错误提示。 */
    void refresh();
    /** @brief 获取选中记录；record 接收数据；选中有效返回 true，不修改数据库。 */
    bool selected(SampleRecord *record);
    SampleStore store;
    QLineEdit *channel;
    QDoubleSpinBox *value;
    QLabel *status;
    QTableView *table;
    QStandardItemModel *model;
    bool ready = false;
};
#endif
```

### sqlitedemo.cpp

[打开源码](../../demos/database/sqlitedemo.cpp)

```cpp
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
```

## 本项目复用的代码

- [common/samplestore.h](../../advanced/common/samplestore.h)

- [common/samplestore.cpp](../../advanced/common/samplestore.cpp)

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/sql-driver.html)

- [Qt 官方文档 2](https://doc.qt.io/qt-6/qsqlquery.html)
