#ifndef MDIAREA_H
#define MDIAREA_H

#include <QWidget>

/** @brief QMdiArea 练习页：新建临时文档子窗口，并进行平铺或层叠。 */
class MdiArea : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 创建多文档区域、排列按钮和首个临时文档
     * @param parent 父控件，可为空；页面和子对象遵循 Qt 父子所有权
     * @note 无返回值；在 QApplication 创建后的 GUI 线程调用，文档仅驻留内存。
     */
    explicit MdiArea(QWidget *parent = nullptr);
};

#endif
