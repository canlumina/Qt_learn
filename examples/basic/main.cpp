#include "exampleswindow.h"
#include "tools/screenshotcapture.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>
#include <QLibraryInfo>
#include <QLocale>
#include <QTextStream>
#include <QTranslator>

/**
 * @brief 启动独立的控件示例浏览器，或运行指定示例并导出文档截图
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组，由运行时提供
 * @return 0 表示正常退出或截图成功，1 表示截图失败，2 表示命令行参数错误
 * @note QApplication 必须先于 QWidget 创建；截图也运行实际事件循环，窗口管理子对象。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Qt Widgets 分类学习示例与运行截图"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("example"), QStringLiteral("启动后打开指定控件"),
        QStringLiteral("control")});
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("导出实际页面 PNG；须同时指定 --example"),
        QStringLiteral("file")});
    parser.process(app);
    const QString control = parser.value(QStringLiteral("example"));
    const QString screenshot = parser.value(QStringLiteral("screenshot"));
    if (parser.isSet(QStringLiteral("screenshot"))
        && (screenshot.isEmpty() || control.isEmpty())) {
        QTextStream(stderr) << QStringLiteral("--screenshot 必须指定非空的文件路径和 --example 控件名称。\n");
        return 2;
    }
    QTranslator translator;
    if (!screenshot.isEmpty()) {
        app.setApplicationName(QStringLiteral("widget_examples_screenshots"));
        app.setStyle(QStringLiteral("Fusion"));
        app.setFont(QFont(QStringLiteral("Noto Sans CJK SC"), 10));
        QLocale::setDefault(QLocale(QLocale::Chinese, QLocale::China));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QString translations = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
#else
        const QString translations = QLibraryInfo::location(QLibraryInfo::TranslationsPath);
#endif
        if (translator.load(QStringLiteral("qtbase_zh_CN"), translations))
            app.installTranslator(&translator);
    }
    ExamplesWindow window;
    QWidget *page = nullptr;
    if (!control.isEmpty()) {
        page = window.openExample(control);
        if (!page) {
            QTextStream(stderr) << QStringLiteral("未知控件：") << control << '\n';
            return 2;
        }
    }
    if (!screenshot.isEmpty()) {
        window.resize(1120, 720);
        app.setQuitOnLastWindowClosed(false);
        startScreenshotCapture(app, page, control, screenshot);
    }
    window.show();
    return app.exec();
}
