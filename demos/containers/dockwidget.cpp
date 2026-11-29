#include "dockwidget.h"

#include <QDockWidget>
#include <QLabel>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

DockWidget::DockWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setAlignment(Qt::AlignTop);
    auto *description = new QLabel(tr("嵌入一个主窗口，提供可拖动日志面板和恢复显示按钮。"), this);
    description->setWordWrap(true);
    layout->addWidget(description);
    // 所有界面操作在 GUI 线程；子控件由 Qt 的父子对象机制自动释放。
    auto *window = new QMainWindow(this);
    /* 将内层主窗口作为普通子控件嵌入页面，使用它提供的停靠区域。 */
    window->setWindowFlags(Qt::Widget);
    window->setCentralWidget(new QLabel(tr("中央编辑区域"), window));
    auto *dock = new QDockWidget(tr("日志面板"), window);
    /* 限制可停靠区域；初始停靠位置由下方 addDockWidget() 指定。 */
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
    auto *log = new QPlainTextEdit(dock);
    log->setReadOnly(true);
    log->setPlainText(tr("拖动标题栏可改变停靠位置。"));
    dock->setWidget(log);
    window->addDockWidget(Qt::BottomDockWidgetArea, dock);
    auto *show = new QToolButton(this);
    /* 复用面板的显示切换动作，关闭面板后仍可通过按钮恢复显示。 */
    show->setDefaultAction(dock->toggleViewAction());
    layout->addWidget(show);
    layout->addWidget(window, 1);
}
