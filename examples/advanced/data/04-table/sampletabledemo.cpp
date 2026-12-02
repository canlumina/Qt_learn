#include "sampletabledemo.h"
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
#include <QAbstractItemModel>
#include <QSaveFile>
#include <QStringList>

namespace {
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
        status->setText(exportCsv(path, proxy, &error) ? tr("已导出当前可见顺序。") : error);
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
