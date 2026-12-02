#include "canvasdemo.h"
#include <QColorDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

ShapeCanvas::ShapeCanvas(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(300, 240);
    setObjectName("shapeCanvas");
}

void ShapeCanvas::setColor(const QColor &value)
{
    if (value.isValid()) { color = value; update(); }
}

void ShapeCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);
    painter.setRenderHint(QPainter::Antialiasing);
    // 逻辑坐标保持固定，画面随实际控件尺寸等比缩放并居中。
    const qreal scale = qMin(width() / 500.0, height() / 320.0);
    painter.translate((width() - 500 * scale) / 2, (height() - 320 * scale) / 2);
    painter.scale(scale, scale);
    painter.setPen(QPen(color, 3));
    painter.setBrush(color.lighter(160));
    painter.drawRect(QRectF(35, 55, 180, 120));
    painter.drawEllipse(QRectF(280, 55, 140, 140));
    painter.drawLine(QPointF(35, 230), QPointF(450, 260));
    painter.setPen(Qt::black);
    painter.drawText(QRectF(25, 10, 450, 35), Qt::AlignCenter, tr("QPainter：矩形、椭圆、线和文字"));
    painter.drawText(QRectF(25, 275, 450, 30), Qt::AlignCenter, tr("修改状态 → update() → paintEvent()"));
}

CanvasDemo::CanvasDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("05 自定义画布：遮挡恢复与窗口缩放后仍由状态重绘。"), this));
    auto *row = new QHBoxLayout;
    auto *color = new QPushButton(tr("选择颜色"), this);
    auto *save = new QPushButton(tr("导出 PNG"), this);
    row->addWidget(color);
    row->addWidget(save);
    layout->addLayout(row);
    canvas = new ShapeCanvas(this);
    layout->addWidget(canvas, 1);
    status = new QLabel(tr("只导出画布区域。"), this);
    layout->addWidget(status);
    connect(color, &QPushButton::clicked, this, [this] {
        canvas->setColor(QColorDialog::getColor(Qt::blue, this));
    });
    connect(save, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("保存画布"), QString(), tr("PNG (*.png)"));
        if (!path.isEmpty())
            status->setText(canvas->grab().save(path, "PNG") ? tr("PNG 已保存。") : tr("保存失败，请检查路径和权限。"));
    });
}
