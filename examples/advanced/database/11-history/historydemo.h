#ifndef HISTORYDEMO_H
#define HISTORYDEMO_H
#include <QWidget>
class QLineEdit;
class QDateTimeEdit;
class QStandardItemModel;
class QLabel;
#include <QList>
#include <QSqlDatabase>
#include <QString>

struct SampleRecord {
    qint64 id = 0;
    qint64 timeMs = 0;
    QString channel;
    double value = 0;
};

/** @brief 仅在创建它的线程使用的 SQLite 采样仓库；查询均为局部对象。 */
class SampleStore {
public:
    /** @brief 创建唯一连接名；无参数、无返回值，此时不创建数据库文件。 */
    SampleStore();
    /** @brief 关闭连接并从 Qt 连接表移除；无参数、无返回值，不得保留外部查询引用。 */
    ~SampleStore();
    SampleStore(const SampleStore &) = delete;
    SampleStore &operator=(const SampleStore &) = delete;
    /** @brief 打开 path 并建表、索引；error 接收错误；成功返回 true；只在所属线程调用。 */
    bool open(const QString &path, QString *error);
    /** @brief 插入 records 并使用事务保证整批成功；error 接收原因；成功返回 true。 */
    bool insertBatch(const QList<SampleRecord> &records, QString *error);
    /** @brief 按通道及闭区间毫秒时间分页查询；channel 空串表示全部；limit 为 1～1000，offset 非负；成功返回 true。 */
    bool fetch(const QString &channel, qint64 from, qint64 to, int limit, int offset,
        QList<SampleRecord> *records, QString *error) const;
private:
    /** @brief 释放连接句柄再移除命名连接；无参数、无返回值，只在无查询存活时调用。 */
    void close();
    /** @brief 检查记录范围；record 为待写内容，error 接收原因；有效返回 true。 */
    bool validate(const SampleRecord &record, QString *error) const;
    QString connectionName;
    QSqlDatabase database;
};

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
