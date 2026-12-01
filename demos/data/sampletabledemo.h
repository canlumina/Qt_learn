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
