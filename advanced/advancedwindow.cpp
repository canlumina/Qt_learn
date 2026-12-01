#include "advancedwindow.h"
#include "demos/io/textfiledemo.h"
#include "demos/io/logfiledemo.h"
#include "demos/io/configdemo.h"
#include "demos/data/sampletabledemo.h"
#include "demos/painting/canvasdemo.h"
#include "demos/painting/livecurvedemo.h"
#ifdef ADVANCED_NETWORK
#include "demos/network/tcpdemo.h"
#include "demos/network/httpdemo.h"
#include "demos/network/udpdemo.h"
#endif
#ifdef ADVANCED_DATABASE
#include "demos/database/sqlitedemo.h"
#include "demos/database/historydemo.h"
#endif
#ifdef ADVANCED_MULTIMEDIA
#include "demos/multimedia/audioplayerdemo.h"
#include "demos/multimedia/videoplayerdemo.h"
#endif
#ifdef ADVANCED_PROJECTS
#include "demos/projects/acquisitiondemo.h"
#endif
#include <QCloseEvent>
#include <QLabel>
#include <QListWidget>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
/** @brief 以 parent 为父对象创建指定 Page；返回新页面，仅 GUI 线程调用。 */
template <typename Page> QWidget *createPage(QWidget *parent) { return new Page(parent); }
struct ProjectEntry { const char *id; const char *title; QWidget *(*create)(QWidget *); };
const ProjectEntry entries[] = {
    {"01-text", "01 文本编辑器", &createPage<TextFileDemo>},
    {"02-log", "02 日志记录器", &createPage<LogFileDemo>},
    {"03-config", "03 配置与 JSON", &createPage<ConfigDemo>},
    {"04-table", "04 数据表格", &createPage<SampleTableDemo>},
    {"05-canvas", "05 自定义画布", &createPage<CanvasDemo>},
    {"06-curve", "06 实时曲线", &createPage<LiveCurveDemo>},
#ifdef ADVANCED_NETWORK
    {"07-tcp", "07 TCP 通信", &createPage<TcpDemo>},
    {"08-http", "08 HTTP JSON", &createPage<HttpDemo>},
    {"09-udp", "09 UDP 数据报", &createPage<UdpDemo>},
#endif
#ifdef ADVANCED_DATABASE
    {"10-sqlite", "10 SQLite 增删改查", &createPage<SqliteDemo>},
    {"11-history", "11 历史查询", &createPage<HistoryDemo>},
#endif
#ifdef ADVANCED_MULTIMEDIA
    {"12-audio", "12 音频播放器", &createPage<AudioPlayerDemo>},
    {"13-video", "13 视频播放器", &createPage<VideoPlayerDemo>},
#endif
#ifdef ADVANCED_PROJECTS
    {"14-acquisition", "14 数据采集上位机", &createPage<AcquisitionDemo>},
#endif
};
}

AdvancedWindow::AdvancedWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("Qt 进阶项目学习")); resize(1180, 800);
    auto *central = new QWidget(this); setCentralWidget(central);
    auto *layout = new QVBoxLayout(central);
    auto *hint = new QLabel(tr("项目文档见 docs/advanced/；页面按需创建。文件与数据库默认写入应用数据目录。"), this);
    hint->setWordWrap(true); layout->addWidget(hint);
    auto *splitter = new QSplitter(Qt::Horizontal, central);
    list = new QListWidget(splitter); list->setObjectName("advancedNavigation");
    stack = new QStackedWidget(splitter);
    splitter->addWidget(list); splitter->addWidget(stack);
    splitter->setChildrenCollapsible(false); splitter->setSizes({230, 900});
    layout->addWidget(splitter, 1);
    for (const auto &entry : entries) {
        auto *item = new QListWidgetItem(QString::fromUtf8(entry.title), list);
        item->setData(Qt::UserRole, QString::fromLatin1(entry.id));
    }
    connect(list, &QListWidget::currentRowChanged, this, &AdvancedWindow::showProject);
    list->setCurrentRow(0);
}

AdvancedWindow::~AdvancedWindow()
{
    list->disconnect(this);
}

void AdvancedWindow::showProject(int row)
{
    if (row < 0 || row >= list->count()) return;
    const QString id = list->item(row)->data(Qt::UserRole).toString();
    // 多媒体切页时停止声音；文本切页保留未保存内容，退出时统一询问。
#ifdef ADVANCED_MULTIMEDIA
    if (auto *media = qobject_cast<MediaPanel *>(stack->currentWidget())) media->stopPlayback();
#endif
    if (!pages.contains(id)) { pages[id] = entries[row].create(stack); stack->addWidget(pages[id]); }
    stack->setCurrentWidget(pages[id]);
}

QWidget *AdvancedWindow::openProject(const QString &id)
{
    for (int row = 0; row < list->count(); ++row)
        if (list->item(row)->data(Qt::UserRole).toString() == id) {
            list->setCurrentRow(row); return pages.value(id);
        }
    return nullptr;
}

QStringList AdvancedWindow::projectIds() const
{
    QStringList result;
    for (int row = 0; row < list->count(); ++row) result << list->item(row)->data(Qt::UserRole).toString();
    return result;
}

void AdvancedWindow::closeEvent(QCloseEvent *event)
{
    for (auto *page : pages) {
        if (auto *editor = qobject_cast<TextFileDemo *>(page))
            if (!editor->canClose()) { event->ignore(); return; }
#ifdef ADVANCED_PROJECTS
        if (auto *project = qobject_cast<AcquisitionDemo *>(page))
            if (!project->finish()) { event->ignore(); return; }
#endif
    }
    event->accept();
}
