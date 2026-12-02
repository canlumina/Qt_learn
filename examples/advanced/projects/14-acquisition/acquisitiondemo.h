#ifndef ACQUISITIONDEMO_H
#define ACQUISITIONDEMO_H
#include <QWidget>
#include <QVector>
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTimer;
class QTcpSocket;
class QStandardItemModel;
class QLabel;
#include <QByteArray>
#include <QJsonObject>
#include <QList>
/** @brief 每行一个 UTF-8 JSON 对象；处理 TCP 拆分和合并，并限制单帧 64 KiB。 */
class JsonLineDecoder {
public:
    /** @brief 追加 bytes 并返回完整对象到 objects；error 接收错误；成功返回 true，失败清空缓冲。 */
    bool feed(const QByteArray &bytes, QList<QJsonObject> *objects, QString *error);
    /** @brief 清空未完成帧；无参数、无返回值，断线或新连接前调用。 */
    void clear();
private:
    QByteArray pending;
};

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

/** @brief 保存最近 300 点并绘制 0～100 数值曲线；由采集页面更新。 */
class CurveCanvas : public QWidget {
public:
    /** @brief 初始化有限容量曲线；parent 管理控件；无返回值。 */
    explicit CurveCanvas(QWidget *parent = nullptr);
    /** @brief 追加有效数值 value；超出 0～100 时钳位，非有限值忽略；无返回值，仅 GUI 线程。 */
    void appendValue(double value);
protected:
    /** @brief 根据缓存绘制坐标轴和曲线；event 由 Qt 提供；无返回值。 */
    void paintEvent(QPaintEvent *event) override;
private:
    QVector<double> values;
};

/** @brief 综合项目：模拟或 TCP 采样，实时显示，事务入库，历史查询与 CSV 导出。 */
class AcquisitionDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建综合页面；parent 管理控件；无返回值，不自动连接、采样或写入。 */
    explicit AcquisitionDemo(QWidget *parent = nullptr);
    /** @brief 关闭定时任务和网络回调，再尝试提交待写数据；无参数、无返回值，顶层窗口正常关闭时先执行 closeEvent。 */
    ~AcquisitionDemo() override;
    /** @brief 停止采样并刷新待写队列；成功返回 true，失败保留队列供重试，供停止按钮和关闭事件调用。 */
    bool finish();
protected:
    /** @brief 关闭顶层窗口前提交待写队列；event 为 Qt 关闭事件；无返回值，失败时保留窗口。 */
    void closeEvent(QCloseEvent *event) override;
private:
    /** @brief 开始模拟或 TCP 采样；无参数、无返回值，先打开独立的采集数据库。 */
    void start();
    /** @brief 检验并接收一条采样；channel/time/value 为输入；成功返回 true，队列满时暂停采集。 */
    bool acceptSample(const QString &channel, qint64 time, double value);
    /** @brief 将待写数据作为一个事务提交；成功返回 true，失败保留数据并报告原因。 */
    bool flush();
    /** @brief 停止定时器和网络，恢复输入权限；无参数、无返回值，不清空待写数据。 */
    void pause();
    /** @brief 解码 TCP JSON 行；无参数、无返回值，非法数据停止采集。 */
    void receive();
    /** @brief 查询采集数据库的最近 200 条并替换表格；无参数、无返回值，不导出或清空数据库。 */
    void showHistory();
    QComboBox *source;
    QLineEdit *host;
    QSpinBox *port;
    QTimer *sampleTimer;
    QTimer *flushTimer;
    QTimer *connectTimer;
    QTcpSocket *socket;
    QStandardItemModel *model;
    CurveCanvas *curve;
    QLabel *status;
    SampleStore store;
    QList<SampleRecord> pending;
    JsonLineDecoder decoder;
    bool ready = false;
    bool running = false;
    double phase = 0;
};
#endif
