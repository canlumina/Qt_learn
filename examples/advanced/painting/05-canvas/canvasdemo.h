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
