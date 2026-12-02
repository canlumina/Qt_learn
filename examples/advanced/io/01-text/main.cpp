#include "textfiledemo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QTimer>

/**
 * @brief 启动 UTF-8 文本编辑器，或按命令行选项保存启动界面
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 0 表示正常退出或截图成功，1 表示截图失败
 * @note QApplication 必须先于窗口创建，并在窗口销毁前保持有效。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // 沿用原进阶示例的组织名和应用名，保持 Qt 应用标识一致。
    app.setOrganizationName(QStringLiteral("QtLearn"));
    app.setApplicationName(QStringLiteral("advanced_examples"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("将实际启动界面保存为 PNG"),
        QStringLiteral("file")});
    parser.process(app);
    const bool capture = parser.isSet(QStringLiteral("screenshot"));
    if (capture) {
        // 文档截图使用固定的样式和字体，便于在同一环境复现界面。
        app.setStyle(QStringLiteral("Fusion"));
        app.setFont(QFont(QStringLiteral("Noto Sans CJK SC"), 10));
    }

    TextFileDemo window;
    window.setWindowTitle(QStringLiteral("UTF-8 文本编辑器"));
    window.resize(950, 740);
    window.show();

    if (capture) {
        const QString path = parser.value(QStringLiteral("screenshot"));
        // 在事件循环启动后执行一次截图，为窗口布局和绘制留出时间。
        // path 按值捕获。以 window 作为回调上下文，窗口销毁后回调不会执行。
        // 回调没有参数，通过退出码报告目录创建或 PNG 保存结果。
        QTimer::singleShot(700, &window, [&app, &window, path] {
            const bool saved = !path.isEmpty() && QDir().mkpath(QFileInfo(path).absolutePath())
                && window.grab().save(path, "PNG");
            app.exit(saved ? 0 : 1);
        });
    }
    // 进入事件循环，处理按钮点击、窗口绘制、计时器及关闭请求。
    return app.exec();
}
