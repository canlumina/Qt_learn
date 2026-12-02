#ifndef LIVECURVEDEMO_H
#define LIVECURVEDEMO_H
#include <QWidget>
#include <QVector>
class QTimer;
class QLabel;
/** @brief 保存最近 300 点并绘制 0～100 数值曲线；供综合项目复用。 */
class CurveCanvas : public QWidget {
public:
    /** @brief 初始化有限容量曲线；parent 管理控件；无返回值。 */
    explicit CurveCanvas(QWidget *parent = nullptr);
    /** @brief 追加有效数值 value；超出 0～100 时钳位，非有限值忽略；无返回值，仅 GUI 线程。 */
    void appendValue(double value);
    /** @brief 清空采样并请求重绘；无参数，无返回值。 */
    void clearValues();
    /** @brief 返回当前保留点数；无参数，不修改状态。 */
    int pointCount() const;
protected:
    /** @brief 根据缓存绘制坐标轴和曲线；event 由 Qt 提供；无返回值。 */
    void paintEvent(QPaintEvent *event) override;
private:
    QVector<double> values;
};
/** @brief 定时生成模拟值，学习开始、暂停和清空曲线。 */
class LiveCurveDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建曲线页；parent 管理控件；无返回值，不自动启动定时器。 */
    explicit LiveCurveDemo(QWidget *parent = nullptr);
    /** @brief 生成一个模拟点并回显计数；无参数、无返回值。 */
    void sample();
private:
    CurveCanvas *canvas;
    QTimer *timer;
    QLabel *status;
    double phase = 0;
};
#endif
