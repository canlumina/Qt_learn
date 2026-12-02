# 04-table 采样数据表格与 CSV

[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)

## 做什么、为什么学

理解源模型、代理和视图，学习数值排序、通道筛选以及正确删除代理选中行。

使用的 Qt 模块为 Gui / Widgets

常用 API 包括 QStandardItemModel、QSortFilterProxyModel::mapToSource、QTableView、Qt::DisplayRole。

## 数据流

模拟值 → 源模型 → 筛选排序代理 → QTableView；删除时代理索引映射到源模型；导出读取代理当前顺序。

## 构建和运行

在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。

```bash
cmake -S examples/advanced/data/04-table -B build/advanced/04-table/build \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build/advanced/04-table/build
./build/advanced/04-table/build/sampletabledemo
```

也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../examples/advanced/data/04-table/CMakeLists.txt)。

## 实际启动界面

截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。操作后的效果可按下面的步骤复现。

![采样数据表格与 CSV启动界面](../images/04-table.png)

## 操作与检查

1. 点击数值表头排序，核对 0、7.25、14.5 等按数字排列。
2. 输入 CH1 筛选，添加数据观察源模型与可见行数的区别。
3. 排序筛选后选中一行删除，确认删除的是所选数据。
4. 导出 CSV，核对列顺序及筛选结果；此示例只导出，不导入 CSV。

## 限制与错误处理

最多保留 1000 行，不允许直接编辑；CSV 为 UTF-8，所有字段加双引号，内部引号翻倍；不实现电子表格公式执行。

## 继续练习

- 用自定义 QAbstractTableModel 代替 QStandardItemModel。
- 增加严格格式的 CSV 导入和逐行错误提示。

## 完整源码

### CMakeLists.txt

[打开文件](../../../examples/advanced/data/04-table/CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.19)
project(sampletabledemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(sampletabledemo
    main.cpp
    sampletabledemo.h
    sampletabledemo.cpp
)
target_compile_features(sampletabledemo PRIVATE cxx_std_17)
target_link_libraries(sampletabledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
```

### main.cpp

[打开文件](../../../examples/advanced/data/04-table/main.cpp)

```cpp
#include "sampletabledemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动采样数据表格与 CSV，也可捕获实际启动界面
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

    SampleTableDemo window;
    window.setWindowTitle(QStringLiteral("采样数据表格与 CSV"));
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

### sampletabledemo.h

[打开文件](../../../examples/advanced/data/04-table/sampletabledemo.h)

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

[打开文件](../../../examples/advanced/data/04-table/sampletabledemo.cpp)

```cpp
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
```

## Qt 官方文档

- [model-view-programming](https://doc.qt.io/qt-6/model-view-programming.html)
