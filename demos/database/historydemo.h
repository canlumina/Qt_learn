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
