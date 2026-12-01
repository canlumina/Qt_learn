#ifndef ADVANCEDWINDOW_H
#define ADVANCEDWINDOW_H
#include <QMainWindow>
#include <QMap>
class QListWidget;
class QStackedWidget;
/** @brief 进阶项目浏览器；页面按需创建，关闭时检查文档和待写采集数据。 */
class AdvancedWindow : public QMainWindow {
    Q_OBJECT
public:
    /** @brief 创建导航；parent 管理窗口；无返回值，不自动运行网络或采样任务。 */
    explicit AdvancedWindow(QWidget *parent = nullptr);
    /** @brief 在页面索引成员销毁前断开导航回调；无参数、无返回值，子控件仍由 Qt 释放。 */
    ~AdvancedWindow() override;
    /** @brief 按项目 id 打开页面；返回页面指针，未知或缺模块返回 nullptr；GUI 线程。 */
    QWidget *openProject(const QString &id);
    /** @brief 返回已构建的项目 ID；无参数，不修改页面。 */
    QStringList projectIds() const;
protected:
    /** @brief 关闭前检查编辑器和采集队列；event 可被拒绝；无返回值，可能显示模态提示。 */
    void closeEvent(QCloseEvent *event) override;
private:
    /** @brief 显示导航第 row 项，首次访问时创建；越界忽略；无返回值。 */
    void showProject(int row);
    QListWidget *list;
    QStackedWidget *stack;
    QMap<QString, QWidget *> pages;
};
#endif
