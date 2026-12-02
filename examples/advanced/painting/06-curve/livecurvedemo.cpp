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
