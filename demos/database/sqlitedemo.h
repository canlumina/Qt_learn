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
