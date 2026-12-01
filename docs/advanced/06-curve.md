# 06-curve：有限容量实时曲线

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

从数据点到像素坐标完成一条实时曲线，理解刷新频率和内存边界。

**Qt 模块**：Gui / Widgets

**常用 API**：QTimer、QVector、QPainterPath、QRectF、QPainter 裁剪。

## 数据流

100 ms 定时生成正弦值 → 保存最近 300 点 → update → 0～100 数值映射到画图区，Y 轴反向。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 06-curve
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![有限容量实时曲线 默认界面](images/06-curve.png)

## 操作与检查

1. 观察预置 120 点，点击开始继续推进曲线。

2. 暂停后添加一点，确认只增加一个模拟值。

3. 连续运行超过 300 点，确认缓存仍是 300。

4. 清空后重新采样并缩放窗口，检查坐标轴和曲线。


## 限制与错误处理

固定 0～100 纵轴和 300 点横轴，单曲线；没有图表库依赖，不包含缩放、游标或时间刻度。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 加入多曲线及图例。

- 改为环形缓冲和时间横轴，比较采样与绘制频率。


## 完整源码

### livecurvedemo.h

[打开源码](../../demos/painting/livecurvedemo.h)

```cpp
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
```

### livecurvedemo.cpp

[打开源码](../../demos/painting/livecurvedemo.cpp)

```cpp
#include "livecurvedemo.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

CurveCanvas::CurveCanvas(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(300, 220);
    setObjectName("curveCanvas");
}

void CurveCanvas::appendValue(double value)
{
    if (!std::isfinite(value)) return;
    if (values.size() == 300) values.remove(0);
    values.append(qBound(0.0, value, 100.0));
    update();
}

void CurveCanvas::clearValues()
{
    values.clear();
    update();
}

int CurveCanvas::pointCount() const
{
    return values.size();
}

void CurveCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), Qt::white);
    const QRectF plot = QRectF(rect()).adjusted(45, 20, -20, -35);
    for (int i = 0; i <= 5; ++i) {
        const qreal y = plot.bottom() - plot.height() * i / 5.0;
        painter.setPen(QColor(220, 225, 230));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(Qt::black);
        painter.drawText(QRectF(0, y - 10, 38, 20), Qt::AlignRight | Qt::AlignVCenter, QString::number(i * 20));
    }
    painter.drawRect(plot);
    painter.drawText(QRectF(plot.left(), plot.bottom() + 5, plot.width(), 25), Qt::AlignCenter, tr("最近 300 点（固定横轴容量）"));
    QPainterPath line;
    for (int i = 0; i < values.size(); ++i) {
        const QPointF point(plot.left() + plot.width() * i / 299.0,
            plot.bottom() - values[i] * plot.height() / 100.0);
        if (i == 0) line.moveTo(point); else line.lineTo(point);
    }
    painter.save();
    painter.setClipRect(plot);
    painter.setPen(QPen(QColor(20, 120, 190), 2));
    painter.drawPath(line);
    painter.restore();
}

LiveCurveDemo::LiveCurveDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("06 实时曲线：100 ms 采样，数据和画面分离，内存容量固定。"), this));
    auto *row = new QHBoxLayout;
    auto *start = new QPushButton(tr("开始 / 暂停"), this);
    auto *once = new QPushButton(tr("添加一点"), this);
    auto *clear = new QPushButton(tr("清空"), this);
    for (auto *button : {start, once, clear}) row->addWidget(button);
    layout->addLayout(row);
    canvas = new CurveCanvas(this);
    status = new QLabel(this);
    layout->addWidget(canvas, 1);
    layout->addWidget(status);
    timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer, &QTimer::timeout, this, &LiveCurveDemo::sample);
    connect(once, &QPushButton::clicked, this, &LiveCurveDemo::sample);
    connect(start, &QPushButton::clicked, this, [this] {
        if (timer->isActive()) timer->stop(); else timer->start();
    });
    connect(clear, &QPushButton::clicked, this, [this] { canvas->clearValues(); status->setText(tr("已清空。")); });
    for (int i = 0; i < 120; ++i) sample();
}

void LiveCurveDemo::sample()
{
    phase += 0.08;
    const double value = 50 + std::sin(phase) * 35;
    canvas->appendValue(value);
    status->setText(tr("当前值 %1，保留 %2 / 300 点。").arg(value, 0, 'f', 2).arg(canvas->pointCount()));
}
```


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qpainterpath.html)
