#ifndef CONFIGDEMO_H
#define CONFIGDEMO_H
#include <QWidget>
#include <QJsonObject>
class QLineEdit;
class QSpinBox;
class QLabel;
/** @brief 用 QSettings 保存参数，并通过 JSON 交换经过校验的配置。 */
class ConfigDemo : public QWidget {
    Q_OBJECT
public:
    /** @brief 创建配置表单并恢复已有 INI；parent 管理子控件；无返回值，仅 GUI 线程。 */
    explicit ConfigDemo(QWidget *parent = nullptr);
    /** @brief 校验 object 的字段后整体应用；error 接收原因；成功返回 true，失败不改表单。 */
    bool applyJson(const QJsonObject &object, QString *error);
    /** @brief 获取当前参数对象；无参数，返回 JSON，不写磁盘。 */
    QJsonObject configuration() const;
    /** @brief 将当前参数保存到独立 INI；成功返回 true，状态栏显示失败原因。 */
    bool saveSettings();
private:
    QLineEdit *name;
    QSpinBox *interval;
    QLabel *status;
};
#endif
