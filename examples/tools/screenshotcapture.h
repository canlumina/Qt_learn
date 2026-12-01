#ifndef SCREENSHOTCAPTURE_H
#define SCREENSHOTCAPTURE_H

#include <QString>

class QApplication;
class QWidget;

/**
 * @brief 安排示例页面的实际运行截图，必要时再捕获菜单或对话框
 * @param app 已创建的 GUI 应用，捕获结束后以成功或失败状态退出事件循环
 * @param page 已选中的示例页面，不能为空，生命周期应覆盖整个截图过程
 * @param control 注册表中的控件名称
 * @param file 页面 PNG 的输出路径，弹窗另存为同目录下的“文件名-popup.png”
 * @note 无返回值；GUI 线程调用，须随后进入事件循环；仅截图模式执行演示交互。
 */
void startScreenshotCapture(QApplication &app, QWidget *page,
    const QString &control, const QString &file);

#endif
