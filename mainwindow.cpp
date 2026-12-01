#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "demos/buttons/pushbuttondemo.h"
#include "demos/buttons/radiobuttondemo.h"
#include "demos/buttons/checkboxdemo.h"
#include "demos/buttons/commandlinkbutton.h"
#include "demos/buttons/dialogbuttonbox.h"
#include "demos/inputs/combobox.h"
#include "demos/inputs/lineedit.h"
#include "demos/inputs/spinbox.h"
#include "demos/inputs/textedit.h"
#include "demos/inputs/plaintextedit.h"
#include "demos/layouts/vboxlayout.h"
#include "demos/layouts/hboxlayout.h"
#include "demos/layouts/gridlayout.h"
#include "demos/layouts/formlayout.h"
#include "demos/display/lable.h"
#include "demos/display/progressbar.h"
#include "demos/display/graphicsview.h"
#include "demos/display/frame.h"
#include "demos/containers/widget.h"
#include "demos/containers/groupbox.h"
#include "demos/containers/tabwidget.h"
#include "demos/containers/stackwidget.h"
#include "demos/containers/dockwidget.h"
#include "demos/containers/mdiarea.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QStackedWidget>

/**
 * @brief 初始化主窗口布局并注册各分类的示例页面
 * @param parent 父窗口，可为空；父对象负责管理本窗口的生命周期
 * @note 无返回值，须在 GUI 线程且 QApplication 创建后调用；子控件由 Qt 管理。
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    /* 要放在 setupUi() 之后，否则会被 .ui 文件里的 800x600 覆盖 */
    this->setGeometry(0, 0, 800, 480);

    listWidget = new QListWidget(this);
    listWidget->setFixedWidth(150);
    stackedWidget = new QStackedWidget(this);

    /* 左右排列：目录 | 示例页面 */
    QHBoxLayout *layout = new QHBoxLayout(ui->centralwidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(listWidget);
    layout->addWidget(stackedWidget);

    /* 点击目录的第 n 项，右侧就切换到第 n 个页面 */
    connect(listWidget, SIGNAL(currentRowChanged(int)),
            stackedWidget, SLOT(setCurrentIndex(int)));

    /* ---- 示例注册处 ----
     * 新增一个示例只需三步：
     *   1. 在 demos/ 对应分类下新建 xxxdemo.h / xxxdemo.cpp（通常继承 QWidget）
     *   2. 把这两个文件加进 CMakeLists.txt 的 add_executable()
     *   3. 在本文件 #include 它，并在下面加一行 addDemo() */
    addDemo("QPushButton", new PushButtonDemo(this));
    addDemo("QRadioButton", new RadioButtonDemo(this));
    addDemo("QCheckBox", new CheckBoxDemo(this));
    addDemo("QCommandLinkButton", new CommandLinkButton(this));
    addDemo("QDialogButtonBox", new DialogButtonBox(this));
    addDemo("QComboBox", new ComboBox(this));
    addDemo("QLineEdit", new LineEdit(this));
    addDemo("QSpinBox", new SpinBox(this));
    addDemo("QTextEdit", new TextEdit(this));
    addDemo("QPlainTextEdit", new PlainTextEdit(this));
    addDemo("QVBoxLayout", new VBoxLayout(this));
    addDemo("QHBoxLayout", new HBoxLayout(this));
    addDemo("QGridLayout", new GridLayoutExample(this));
    addDemo("QFormLayout", new FormLayout(this));
    addDemo("QLabel", new Lable(this));
    addDemo("QProgressBar", new ProgressBar(this));
    addDemo("QGraphicsView", new GraphicsView(this));
    addDemo("QFrame", new Frame(this));
    addDemo("QWidget", new Widget(this));
    addDemo("QGroupBox", new GroupBox(this));
    addDemo("QTabWidget", new TabWidget(this));
    addDemo("QStackedWidget", new StackWidget(this));
    addDemo("QDockWidget", new DockWidget(this));
    addDemo("QMdiArea", new MdiArea(this));

    listWidget->setCurrentRow(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::addDemo(const QString &title, QWidget *page)
{
    listWidget->addItem(title);
    stackedWidget->addWidget(page);
}
