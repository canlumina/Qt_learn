#ifndef ACQUISITIONDEMO_H
#define ACQUISITIONDEMO_H
#include <QWidget>
#include "common/samplestore.h"
#include "common/lineprotocol.h"
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTimer;
class QTcpSocket;
class QStandardItemModel;
class CurveCanvas;
class QLabel;
/** @brief 综合项目：模拟或 TCP 采样，实时显示，事务入库，历史查询与 CSV 导出。 */
class AcquisitionDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建综合页面；parent 管理控件；无返回值，不自动连接、采样或写入。 */
    explicit AcquisitionDemo(QWidget *parent = nullptr);
    /** @brief 关闭定时任务和网络回调，再尝试提交待写数据；无参数、无返回值，正常关闭前须先调用 finish。 */
    ~AcquisitionDemo() override;
    /** @brief 停止采样并刷新待写队列；成功返回 true，失败保留队列供重试，供浏览器关闭前调用。 */
    bool finish();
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
