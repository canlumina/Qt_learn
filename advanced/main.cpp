#include "advancedwindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTextStream>
#include <QTimer>

/** @brief 启动进阶浏览器；argc/argv 为命令行参数；返回 0 成功、1 截图失败、2 参数错误；先创建 QApplication。 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("QtLearn"); app.setApplicationName("advanced_examples");
    QCommandLineParser parser; parser.addHelpOption();
    parser.addOption({"project", "Open project ID", "id"});
    parser.addOption({"screenshot", "Capture project page PNG (requires --project)", "file"});
    parser.addOption({"list", "List available project IDs"});
    parser.process(app);
    if (parser.isSet("screenshot")) { app.setStyle("Fusion"); app.setFont(QFont("Noto Sans CJK SC", 10)); }
    AdvancedWindow window;
    if (parser.isSet("list")) { QTextStream(stdout) << window.projectIds().join('\n') << '\n'; return 0; }
    const QString id = parser.value("project");
    QWidget *page = nullptr;
    if (!id.isEmpty()) page = window.openProject(id);
    if ((!id.isEmpty() && !page) || (parser.isSet("screenshot") && (!page || parser.value("screenshot").isEmpty()))) {
        QTextStream(stderr) << QStringLiteral("项目 ID 无效，或截图参数不完整。\n"); return 2;
    }
    window.show();
    if (parser.isSet("screenshot")) {
        const QString path = parser.value("screenshot");
        // 捕获实际页面默认状态；不自动播放声音、联网或写入采样数据。
        QTimer::singleShot(700, &app, [&app, page, path] {
            const bool ok = QDir().mkpath(QFileInfo(path).absolutePath()) && page->grab().save(path, "PNG");
            app.exit(ok ? 0 : 1);
        });
    }
    return app.exec();
}
