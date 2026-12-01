# 05-canvas：自定义画布与 PNG 导出

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

练习自定义 QWidget 绘制，理解颜色状态、逻辑坐标和窗口重绘。

**Qt 模块**：Gui / Widgets

**常用 API**：QWidget::paintEvent、QPainter、QPen、QBrush、坐标平移缩放、QPixmap::save。

## 数据流

颜色按钮改变状态 → update 请求重绘 → paintEvent 中用 QPainter 根据逻辑坐标绘制 → grab 导出实际画布。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 05-canvas
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![自定义画布与 PNG 导出 默认界面](images/05-canvas.png)

## 操作与检查

1. 改变窗口大小，观察图形等比缩放并居中。

2. 选择颜色后遮挡并恢复窗口，确认颜色和图形仍保留。

3. 导出 PNG 并打开图片，确认只包含画布。

4. 选择不可写目标测试保存失败提示。


## 限制与错误处理

第一版绘制固定矩形、椭圆、线和文字，未加入鼠标画笔；导出使用控件实际渲染结果，不是矢量文件。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 保存鼠标轨迹，并在 paintEvent 重画笔迹。

- 将绘制逻辑提取到函数，分别渲染到 QImage 和打印设备。


## 完整源码

### canvasdemo.h

[打开源码](../../demos/painting/canvasdemo.h)

```cpp
#ifndef CANVASDEMO_H
#define CANVASDEMO_H
#include <QWidget>
#include <QColor>
class QLabel;
/** @brief 在 paintEvent 中根据状态绘制形状，窗口恢复时可重新构建画面。 */
class ShapeCanvas : public QWidget {
public:
    /** @brief 创建画布；parent 管理控件；无返回值，仅 GUI 线程。 */
    explicit ShapeCanvas(QWidget *parent = nullptr);
    /** @brief 设置笔刷颜色 color 并请求重绘；无返回值，不立即绘制。 */
    void setColor(const QColor &color);
protected:
    /** @brief 绘制形状、线和文字；event 由 Qt 提供；无返回值，不在此修改业务状态。 */
    void paintEvent(QPaintEvent *event) override;
private:
    QColor color = QColor(35, 120, 190);
};
/** @brief 绘图和 PNG 导出学习页面。 */
class CanvasDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建画布及颜色、导出按钮；parent 管理对象；无返回值。 */
    explicit CanvasDemo(QWidget *parent = nullptr);
private:
    ShapeCanvas *canvas;
    QLabel *status;
};
#endif
```

### canvasdemo.cpp

[打开源码](../../demos/painting/canvasdemo.cpp)

```cpp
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
```


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qpainter.html)
