#include "stackwidget.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

StackWidget::StackWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setAlignment(Qt::AlignTop);
    auto *description = new QLabel(tr("导航列表切换概览与参数页面。"), this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *row = new QHBoxLayout();
    auto *navigation = new QListWidget(this);
    navigation->addItems({tr("概览"), tr("参数")});
    navigation->setMaximumWidth(140);
    auto *stack = new QStackedWidget(this);
    /* 页面添加顺序与导航条目一致：索引 0 为概览，索引 1 为参数。 */
    stack->addWidget(new QLabel(tr("概览页面：设备处于演示模式"), stack));
    auto *parameters = new QWidget(stack);
    auto *form = new QFormLayout(parameters);
    form->addRow(tr("名称："), new QLineEdit(parameters));
    stack->addWidget(parameters);
    row->addWidget(navigation);
    row->addWidget(stack, 1);
    layout->addLayout(row, 1);

    /* 使用当前行号切换页面；页面切换不会销毁参数输入框，其内容会保留。 */
    connect(navigation, &QListWidget::currentRowChanged, stack, &QStackedWidget::setCurrentIndex);
    /* 先建立连接，再选中概览项，使导航选中状态与当前页面一致。 */
    navigation->setCurrentRow(0);
}
