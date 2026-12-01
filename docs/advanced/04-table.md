# 04-table：采样数据表格与 CSV

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

理解源模型、代理和视图，学习数值排序、通道筛选以及正确删除代理选中行。

**Qt 模块**：Gui / Widgets

**常用 API**：QStandardItemModel、QSortFilterProxyModel::mapToSource、QTableView、Qt::DisplayRole。

## 数据流

模拟值 → 源模型 → 筛选排序代理 → QTableView；删除时代理索引映射到源模型；导出读取代理当前顺序。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 04-table
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![采样数据表格与 CSV 默认界面](images/04-table.png)

## 操作与检查

1. 点击数值表头排序，核对 0、7.25、14.5 等按数字排列。

2. 输入 CH1 筛选，添加数据观察源模型与可见行数的区别。

3. 排序筛选后选中一行删除，确认删除的是所选数据。

4. 导出 CSV，核对列顺序及筛选结果；此示例只导出，不导入 CSV。


## 限制与错误处理

最多保留 1000 行，不允许直接编辑；CSV 为 UTF-8，所有字段加双引号，内部引号翻倍；不实现电子表格公式执行。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 用自定义 QAbstractTableModel 代替 QStandardItemModel。

- 增加严格格式的 CSV 导入和逐行错误提示。


## 完整源码

### sampletabledemo.h

[打开源码](../../demos/data/sampletabledemo.h)

```cpp
#ifndef SAMPLETABLEDEMO_H
#define SAMPLETABLEDEMO_H
#include <QWidget>
class QTableView;
class QStandardItemModel;
class QSortFilterProxyModel;
class QLabel;
/** @brief 有界采样表格，通过代理实现数值排序和通道筛选。 */
class SampleTableDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建表格及操作按钮；parent 管理子对象；无返回值，GUI 线程调用。 */
    explicit SampleTableDemo(QWidget *parent = nullptr);
    /** @brief 添加一条模拟数据；无参数、无返回值，源模型最多保留 1000 行。 */
    void addSample();
    /** @brief 删除当前代理选中行；无参数、无返回值，先映射到源模型再删除。 */
    void removeSelected();
private:
    QTableView *table;
    QStandardItemModel *model;
    QSortFilterProxyModel *proxy;
    QLabel *status;
    int sequence = 0;
};
#endif
```

### sampletabledemo.cpp

[打开源码](../../demos/data/sampletabledemo.cpp)

```cpp
#include "sampletabledemo.h"
#include "common/demohelpers.h"
#include <QDateTime>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

SampleTableDemo::SampleTableDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("04 采样表格：点击表头排序；导出当前筛选后的顺序，最多保留 1000 行。"), this));
    auto *row = new QHBoxLayout;
    auto *filter = new QLineEdit(this);
    filter->setPlaceholderText(tr("按通道筛选，例如 CH1"));
    auto *add = new QPushButton(tr("添加数据"), this);
    auto *remove = new QPushButton(tr("删除选中"), this);
    auto *exportButton = new QPushButton(tr("导出 CSV"), this);
    row->addWidget(filter);
    for (auto *button : {add, remove, exportButton}) row->addWidget(button);
    layout->addLayout(row);
    model = new QStandardItemModel(0, 3, this);
    model->setObjectName("samplesModel");
    model->setHorizontalHeaderLabels({tr("时间"), tr("通道"), tr("数值")});
    proxy = new QSortFilterProxyModel(this);
    proxy->setSourceModel(model);
    proxy->setFilterKeyColumn(1);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    table = new QTableView(this);
    table->setObjectName("samplesTable");
    table->setModel(proxy);
    table->setSortingEnabled(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(table, 1);
    status = new QLabel(tr("CSV 使用 UTF-8，所有字段加引号并转义双引号。"), this);
    status->setWordWrap(true);
    layout->addWidget(status);
    connect(filter, &QLineEdit::textChanged, proxy, &QSortFilterProxyModel::setFilterFixedString);
    connect(add, &QPushButton::clicked, this, &SampleTableDemo::addSample);
    connect(remove, &QPushButton::clicked, this, &SampleTableDemo::removeSelected);
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("导出当前表格"), QString(), tr("CSV (*.csv)"));
        if (path.isEmpty()) return;
        QString error;
        status->setText(DemoHelpers::exportCsv(path, proxy, &error) ? tr("已导出当前可见顺序。") : error);
    });
    for (int i = 0; i < 6; ++i) addSample();
}

void SampleTableDemo::addSample()
{
    if (model->rowCount() >= 1000) model->removeRow(0);
    auto *value = new QStandardItem;
    // 存 double 而不是带单位的字符串，保证 2、10、100 按数值排序。
    value->setData((sequence % 17) * 7.25, Qt::DisplayRole);
    model->appendRow({new QStandardItem(QDateTime::currentDateTime().toString(Qt::ISODateWithMs)),
        new QStandardItem(QStringLiteral("CH%1").arg(sequence % 3 + 1)), value});
    ++sequence;
    status->setText(tr("源模型 %1 行，筛选后 %2 行。").arg(model->rowCount()).arg(proxy->rowCount()));
}

void SampleTableDemo::removeSelected()
{
    const QModelIndex source = proxy->mapToSource(table->currentIndex());
    if (!source.isValid()) { status->setText(tr("请先选中一行。")); return; }
    model->removeRow(source.row());
    status->setText(tr("已删除映射到源模型的行。"));
}
```

## 本项目复用的代码

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/model-view-programming.html)
