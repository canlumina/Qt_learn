#ifndef _STACKWIDGET_H_
#define _STACKWIDGET_H_

#include <QWidget>

class StackWidget : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief 创建堆叠页面练习，通过导航列表切换概览与参数页
     * @param parent 父控件，可为空；页面及子控件由 Qt 父子对象机制管理
     * @note 无返回值；须在 QApplication 创建后的 GUI 线程调用，仅演示界面，不操作设备。
     */
    explicit StackWidget(QWidget *parent = nullptr);
};

#endif
