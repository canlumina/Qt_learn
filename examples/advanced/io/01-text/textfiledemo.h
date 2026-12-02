#ifndef TEXTFILEDEMO_H
#define TEXTFILEDEMO_H
#include <QWidget>
class QLabel;
class QPlainTextEdit;

/** @brief 小型 UTF-8 编辑器；完整文档保存使用 QSaveFile。 */
class TextFileDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建编辑页面；parent 管理所有子控件；无返回值，仅 GUI 线程调用。 */
    explicit TextFileDemo(QWidget *parent = nullptr);
    /** @brief 读取 path 并替换正文；成功返回 true；调用方先确认未保存修改，失败保留原文。 */
    bool loadFile(const QString &path);
    /** @brief 保存到 path；成功返回 true 并清除修改标记，失败保留修改状态。 */
    bool saveFile(const QString &path);
    /** @brief 询问未保存修改；允许离开返回 true，取消或保存失败返回 false；可能显示模态提示。 */
    bool canClose();
protected:
    /** @brief 关闭顶层窗口前处理未保存数据；event 为 Qt 关闭事件；无返回值，失败时保留窗口。 */
    void closeEvent(QCloseEvent *event) override;
private:
    /** @brief 选择当前路径或另存为路径；成功返回 true；取消不写文件。 */
    bool saveCurrent(bool saveAs = false);
    /** @brief 更新路径及修改标记；无参数、无返回值；仅更新界面。 */
    void updateCaption();
    QPlainTextEdit *editor;
    QLabel *caption;
    QLabel *status;
    QString currentPath;
};
#endif
