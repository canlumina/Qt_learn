#ifndef _TABWIDGET_H_
#define _TABWIDGET_H_

#include <QWidget>

class TabWidget : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief 创建选项卡练习页，展示连接、采样配置及当前页名称
     * @param parent 父控件，可为空；页面及子控件由 Qt 父子对象机制管理
     * @note 无返回值；须在 QApplication 创建后的 GUI 线程调用，仅演示界面，不连接设备或执行采样。
     */
    explicit TabWidget(QWidget *parent = nullptr);
};

#endif
