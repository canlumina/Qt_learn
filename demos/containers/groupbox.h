#ifndef _GROUPBOX_H_
#define _GROUPBOX_H_

#include <QWidget>

class GroupBox : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief 创建分组框练习页，展示两组独立单选项和可整体禁用的高级配置
     * @param parent 父控件，可为空；页面及子控件由 Qt 父子对象机制管理
     * @note 无返回值；须在 QApplication 创建后的 GUI 线程调用，仅演示界面选项，不配置硬件。
     */
    explicit GroupBox(QWidget *parent = nullptr);
};

#endif
