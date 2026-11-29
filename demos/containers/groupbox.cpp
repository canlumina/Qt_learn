#include "groupbox.h"

#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QVBoxLayout>

GroupBox::GroupBox(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setAlignment(Qt::AlignTop);
    auto *description = new QLabel(tr("两组独立的单选模式，其中高级配置可以整体关闭。"), this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *basic = new QGroupBox(tr("采样方式"), this);
    auto *basicLayout = new QVBoxLayout(basic);
    /* 单选按钮以各自分组框为父控件，同组互斥，两组之间互不影响。 */
    auto *fast = new QRadioButton(tr("快速采样"), basic);
    auto *accurate = new QRadioButton(tr("准确采样"), basic);
    fast->setChecked(true);
    basicLayout->addWidget(fast);
    basicLayout->addWidget(accurate);

    auto *advanced = new QGroupBox(tr("高级配置"), this);
    /* 取消标题旁的勾选会禁用子控件，重新勾选后恢复，原有选中状态保留。 */
    advanced->setCheckable(true);
    advanced->setChecked(true);
    auto *advancedLayout = new QVBoxLayout(advanced);
    auto *autoMode = new QRadioButton(tr("自动模式"), advanced);
    auto *manualMode = new QRadioButton(tr("手动模式"), advanced);
    autoMode->setChecked(true);
    advancedLayout->addWidget(autoMode);
    advancedLayout->addWidget(manualMode);
    layout->addWidget(basic);
    layout->addWidget(advanced);
}
