#include "tabwidget.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

TabWidget::TabWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setAlignment(Qt::AlignTop);
    auto *description = new QLabel(tr("连接配置与采样配置两个选项卡。"), this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *tabs = new QTabWidget(this);
    /* 每页使用独立的容器和表单布局，切换选项卡时保留各页输入。 */
    auto *connection = new QWidget(tabs);
    auto *connectionLayout = new QFormLayout(connection);
    connectionLayout->addRow(tr("设备名称："), new QLineEdit(connection));
    auto *sampling = new QWidget(tabs);
    auto *samplingLayout = new QFormLayout(sampling);
    samplingLayout->addRow(tr("采样次数："), new QSpinBox(sampling));
    tabs->addTab(connection, tr("连接"));
    tabs->addTab(sampling, tr("采样"));
    auto *status = new QLabel(tr("当前页：连接"), this);
    layout->addWidget(tabs);
    layout->addWidget(status);

    /**
     * @brief 在 GUI 线程回显当前选项卡名称
     * @param index 当前页序号，从 0 开始；为 -1 时表示没有当前页
     * @note 无返回值；以 this 为连接上下文，页面销毁时自动断开连接。
     */
    connect(tabs, &QTabWidget::currentChanged, this, [tabs, status](int index) {
        if (index >= 0)
            status->setText(tr("当前页：%1").arg(tabs->tabText(index)));
    });
}
