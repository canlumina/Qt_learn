#ifndef DOCKWIDGET_H
#define DOCKWIDGET_H

#include <QWidget>

/** @brief QDockWidget 练习页：嵌入一个主窗口，提供可拖动日志面板和恢复显示按钮。 */
class DockWidget : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief 创建停靠面板练习页，展示日志面板的停靠、浮动与显示切换
     * @param parent 父控件，可为空；页面和子对象遵循 Qt 父子所有权
     * @note 无返回值；在 QApplication 创建后的 GUI 线程调用，不执行硬件操作。
     */
    explicit DockWidget(QWidget *parent = nullptr);
};

#endif
