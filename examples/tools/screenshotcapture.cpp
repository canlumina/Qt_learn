#include "screenshotcapture.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMenu>
#include <QPixmap>
#include <QProgressDialog>
#include <QPushButton>
#include <QSlider>
#include <QStyle>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

namespace {
/** @brief 管理一次截图会话；所有操作在 GUI 线程内执行，不接入正常浏览流程。 */
class CaptureSession : public QObject {
public:
    /**
     * @brief 初始化捕获上下文和输出路径
     * @param app 应用对象，也是会话的父对象
     * @param page 待捕获页面，不能为空且由浏览器管理
     * @param control 控件名称；用于选择演示交互
     * @param file 页面 PNG 路径
     * @note 无返回值；不取得页面所有权，生命周期随应用结束。
     */
    CaptureSession(QApplication &app, QWidget *page, const QString &control, const QString &file)
        : QObject(&app), app(app), page(page), control(control), file(file)
    {
    }

    /** @brief 启动布局等待及超时保护；无参数、无返回值；不阻塞 GUI 线程。 */
    void start()
    {
        QTimer::singleShot(10000, this, [this] { fail(QStringLiteral("截图等待超时")); });
        QTimer::singleShot(150, this, [this] {
            if (preparePage())
                QTimer::singleShot(650, this, [this] { capturePage(); });
        });
    }

private:
    /**
     * @brief 点击页面中指定文字的按钮，通过原信号槽产生真实演示状态
     * @param text 按钮原始文字，必须与示例实现一致
     * @return 找到并点击返回 true；未找到时报告失败并返回 false
     * @note 点击可能进入对话框的局部事件循环，弹窗捕获定时器必须提前安排。
     */
    bool clickButton(const QString &text)
    {
        for (auto *button : page->findChildren<QPushButton *>()) {
            if (button->text() == text) {
                button->click();
                return true;
            }
        }
        fail(QStringLiteral("找不到演示按钮：") + text);
        return false;
    }

    /**
     * @brief 为部分示例执行少量界面操作，避免空日志或未启动的进度截图
     * @return true 表示状态准备完成；false 表示页面结构不符合预期
     * @note 只调用控件已有操作，不修改示例源码、文件或设备。
     */
    bool preparePage()
    {
        if (control == QStringLiteral("QPlainTextEdit")) {
            pageCaption = QStringLiteral("点击三次“追加日志”后的运行界面，日志由示例原有信号槽生成。");
            for (int index = 0; index < 3; ++index)
                if (!clickButton(QStringLiteral("追加日志")))
                    return false;
        } else if (control == QStringLiteral("QProgressBar")) {
            pageCaption = QStringLiteral("点击“开始 / 重新开始”后，定时器正在推进模拟进度。");
            return clickButton(QStringLiteral("开始 / 重新开始"));
        } else if (control == QStringLiteral("QStatusBar")) {
            pageCaption = QStringLiteral("点击按钮后，状态栏同时显示临时消息和永久模式信息。");
            return clickButton(QStringLiteral("显示 2 秒临时消息"));
        } else if (control == QStringLiteral("QMdiArea")) {
            pageCaption = QStringLiteral("新建第二份临时文档后点击“平铺”，同时显示两个子窗口。");
            return clickButton(QStringLiteral("新建文档")) && clickButton(QStringLiteral("平铺"));
        } else if (control == QStringLiteral("QSlider")) {
            auto *slider = page->findChild<QSlider *>();
            if (!slider) {
                fail(QStringLiteral("找不到亮度滑块"));
                return false;
            }
            slider->setValue(72);
            pageCaption = QStringLiteral("将滑块调整到 72，数值框通过原有双向连接同步为 72%。");
        } else if (control == QStringLiteral("QListWidget")) {
            auto *list = page->findChild<QListWidget *>();
            if (!list || list->count() < 2) {
                fail(QStringLiteral("找不到通道列表"));
                return false;
            }
            list->setCurrentRow(1);
            pageCaption = QStringLiteral("选中第二个通道，底部标签回显当前选中项。");
        } else if (control == QStringLiteral("QAction")) {
            auto *menu = page->findChild<QMenu *>();
            if (!menu || menu->actions().isEmpty()) {
                fail(QStringLiteral("找不到共享菜单动作"));
                return false;
            }
            menu->actions().first()->trigger();
            pageCaption = QStringLiteral("触发“显示网格”动作后，工具栏和状态标签同步更新。");
        }
        return true;
    }

    /**
     * @brief 捕获实际示例区域，并按控件类型安排弹窗操作
     * @note 无参数、无返回值；仅截取浏览器右侧页面，不包含系统桌面或其他应用。
     */
    void capturePage()
    {
        if (!saveWidget(page, file, QStringLiteral("page"), pageCaption))
            return;
        const QString buttonText = popupButton();
        const bool menuExample = control == QStringLiteral("QToolButton")
            || control == QStringLiteral("QMenuBar") || control == QStringLiteral("QAction");
        if (buttonText.isEmpty() && !menuExample) {
            finish();
            return;
        }
        /* 模态 exec() 会进入局部事件循环，先安排定时器，再点击原按钮。 */
        QTimer::singleShot(150, this, [this] { preparePopup(); });
        QTimer::singleShot(550, this, [this] { capturePopup(); });
        if (!buttonText.isEmpty()) {
            clickButton(buttonText);
        } else {
            auto *menu = page->findChild<QMenu *>();
            if (!menu) {
                fail(QStringLiteral("找不到需要展开的菜单"));
                return;
            }
            menu->popup(page->mapToGlobal(QPoint(30, 110)));
        }
    }

    /**
     * @brief 获取需要展开的原示例按钮文字
     * @return 对话框或菜单入口的按钮文字；无需按钮交互时返回空字符串
     * @note 文字只用于自动截图定位，不加入正常产品界面。
     */
    QString popupButton() const
    {
        if (control == QStringLiteral("QMessageBox")) return QStringLiteral("模拟操作确认");
        if (control == QStringLiteral("QFileDialog")) return QStringLiteral("选择文件");
        if (control == QStringLiteral("QDialog")) return QStringLiteral("编辑名称");
        if (control == QStringLiteral("QInputDialog")) return QStringLiteral("输入名称");
        if (control == QStringLiteral("QColorDialog")) return QStringLiteral("选择颜色");
        if (control == QStringLiteral("QFontDialog")) return QStringLiteral("选择字体");
        if (control == QStringLiteral("QProgressDialog")) return QStringLiteral("开始模拟任务");
        if (control == QStringLiteral("QMenu")) return QStringLiteral("显示菜单");
        return QString();
    }

    /**
     * @brief 查找本次示例打开的活动弹出窗口
     * @return 菜单、模态对话框或非模态进度框；未找到返回 nullptr
     * @note 只接受当前页面的后代窗口，不访问其他页面或外部程序。
     */
    QWidget *popupWidget() const
    {
        for (QWidget *widget : {QApplication::activePopupWidget(), QApplication::activeModalWidget()})
            if (widget && page->isAncestorOf(widget))
                return widget;
        /* offscreen 平台不一定设置活动弹窗，回退到当前页拥有的可见窗口。 */
        for (auto *menu : page->findChildren<QMenu *>())
            if (menu->isVisible())
                return menu;
        for (auto *dialog : page->findChildren<QDialog *>())
            if (dialog->isVisible())
                return dialog;
        return nullptr;
    }

    /**
     * @brief 将文件选择器定位到隔离的示例目录，调整弹窗大小
     * @note 无参数、无返回值；只改变当前对话框的视图，不选择或写入用户文件。
     */
    void preparePopup()
    {
        if (auto *dialog = qobject_cast<QFileDialog *>(popupWidget())) {
            const QString directory = QDir::currentPath();
            dialog->setSidebarUrls({QUrl::fromLocalFile(directory)});
            dialog->setDirectory(directory);
            dialog->setHistory({directory});
            dialog->resize(760, 480);
        }
    }

    /**
     * @brief 保存已展开的实际弹窗，再取消对话框并结束会话
     * @note 无参数、无返回值；使用 reject() 退出局部事件循环，不确认任何操作。
     */
    void capturePopup()
    {
        QWidget *popup = popupWidget();
        if (!popup) {
            fail(QStringLiteral("示例未打开预期的菜单或对话框"));
            return;
        }
        const QFileInfo info(file);
        const QString popupFile = info.dir().filePath(info.completeBaseName() + QStringLiteral("-popup.png"));
        const QString caption = QStringLiteral("展开后的实际菜单或对话框（单独抓取弹窗内容，不含系统标题栏）。");
        if (!saveWidget(popup, popupFile, QStringLiteral("popup"), caption))
            return;
        if (auto *dialog = qobject_cast<QDialog *>(popup))
            dialog->reject();
        else
            popup->hide();
        finish();
    }

    /**
     * @brief 将可见控件的真实渲染结果写入 PNG，并记录尺寸和说明
     * @param widget 待捕获的可见控件
     * @param path 输出 PNG 路径
     * @param kind page 表示示例区域，popup 表示弹出窗口
     * @param caption 对应的操作状态说明
     * @return 写入成功返回 true，失败报告错误并返回 false
     * @note QWidget::grab() 在 GUI 线程调用，图像不会混入桌面上的其他窗口。
     */
    bool saveWidget(QWidget *widget, const QString &path, const QString &kind, const QString &caption)
    {
        const QPixmap pixmap = widget->grab();
        if (!widget->isVisible() || pixmap.isNull() || !QDir().mkpath(QFileInfo(path).absolutePath())
            || !pixmap.save(path, "PNG")) {
            fail(QStringLiteral("无法保存截图：") + path);
            return false;
        }
        images.append(QJsonObject{{QStringLiteral("file"), QFileInfo(path).fileName()},
            {QStringLiteral("kind"), kind}, {QStringLiteral("caption"), caption},
            {QStringLiteral("width"), pixmap.width()}, {QStringLiteral("height"), pixmap.height()}});
        return true;
    }

    /** @brief 输出截图元数据并成功退出；无参数、无返回值；由驱动脚本读取标准输出。 */
    void finish()
    {
        if (finished)
            return;
        finished = true;
        const QJsonObject result{{QStringLiteral("control"), control},
            {QStringLiteral("qt_version"), QString::fromLatin1(qVersion())},
            {QStringLiteral("platform"), QGuiApplication::platformName()},
            {QStringLiteral("style"), app.style()->objectName()},
            {QStringLiteral("font"), QFontInfo(app.font()).family()},
            {QStringLiteral("images"), images}};
        QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Compact) << '\n';
        app.exit(0);
    }

    /**
     * @brief 报告捕获失败并退出事件循环
     * @param message 错误原因，不包含用户数据
     * @note 无返回值；使用非零退出码，驱动脚本不得将失败当成有效截图。
     */
    void fail(const QString &message)
    {
        if (finished)
            return;
        finished = true;
        QTextStream(stderr) << control << ": " << message << '\n';
        app.exit(1);
    }

    QApplication &app;
    QWidget *page;
    QString control;
    QString file;
    QString pageCaption = QStringLiteral("示例启动后的实际运行界面。");
    QJsonArray images;
    bool finished = false;
};
}

void startScreenshotCapture(QApplication &app, QWidget *page,
    const QString &control, const QString &file)
{
    auto *session = new CaptureSession(app, page, control, file);
    session->start();
}
