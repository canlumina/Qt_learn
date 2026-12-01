#include "mdiarea.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

MdiArea::MdiArea(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setAlignment(Qt::AlignTop);
    auto *description = new QLabel(tr("新建多个临时文档窗口，提供平铺与层叠。"), this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *area = new QMdiArea(this);
    auto *row = new QHBoxLayout;
    auto *create = new QPushButton(tr("新建文档"), this);
    auto *tile = new QPushButton(tr("平铺"), this);
    auto *cascade = new QPushButton(tr("层叠"), this);

    row->addWidget(create);
    row->addWidget(tile);
    row->addWidget(cascade);
    layout->addLayout(row);
    layout->addWidget(area, 1);

    /**
     * @brief 创建一个独立的临时文档子窗口
     * @note 无参数、无返回值；在 GUI 线程执行，不访问磁盘，关闭后释放文档。
     */
    connect(create, &QPushButton::clicked, this, [area] {
        auto *editor = new QPlainTextEdit;
        editor->setPlainText(tr("临时文档，关闭后内容不保留。"));
        /* addSubWindow() 创建包装窗口并接管编辑器的父子所有权。 */
        auto *subWindow = area->addSubWindow(editor);
        /* 关闭时删除子窗口及其编辑器，不保留隐藏文档，也不保存内容。 */
        subWindow->setAttribute(Qt::WA_DeleteOnClose);
        subWindow->setWindowTitle(tr("临时文档"));
        subWindow->resize(260, 180);
        subWindow->show();
    });

    connect(tile, &QPushButton::clicked, area, &QMdiArea::tileSubWindows);
    connect(cascade, &QPushButton::clicked, area, &QMdiArea::cascadeSubWindows);
    /* 复用同一创建逻辑，页面打开时先显示一份临时文档。 */
    create->click();
}
