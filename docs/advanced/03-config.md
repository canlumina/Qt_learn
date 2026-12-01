# 03-config：INI 配置与 JSON 导入导出

[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)

## 做什么、为什么学

持久化设备参数，并在导入配置前统一校验，避免部分字段生效后才发现错误。

**Qt 模块**：Core / Widgets

**常用 API**：QSettings、QJsonDocument、QJsonObject、QJsonParseError、QStandardPaths。

## 数据流

表单 → JSON 对象 → 字段校验 → QSettings sync；导入 UTF-8 JSON → 解析对象 → 整体验证 → 应用表单。

## 运行方法

```bash
./build/qt5/advanced/advanced_examples --project 03-config
```

先按索引说明构建；Qt 6 请替换二进制目录。

## 实际启动界面

截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。

![INI 配置与 JSON 导入导出 默认界面](images/03-config.png)

## 操作与检查

1. 修改名称和采样间隔，保存 INI 后重启进阶程序，确认恢复。

2. 导出 JSON，观察 name 和 intervalMs。

3. 把间隔改为负数、浮点数或字符串后导入，确认整个表单保持不变。

4. 导入空对象，确认使用文档约定的默认名称和 1000 ms。


## 限制与错误处理

名称 1～80 个字符，间隔 100～60000 的整数；JSON 文件最多 64 KiB；导入只改表单，需点击保存 INI 才持久化；暂不保存主窗口几何信息。

所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。

## 继续练习

- 加入配置版本号及旧版本迁移。

- 增加窗口位置恢复并处理多屏幕布局变化。


## 完整源码

### configdemo.h

[打开源码](../../demos/io/configdemo.h)

```cpp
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
```

### configdemo.cpp

[打开源码](../../demos/io/configdemo.cpp)

```cpp
#include "configdemo.h"
#include "common/demohelpers.h"
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>

ConfigDemo::ConfigDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("03 参数配置：INI 持久化，JSON 导入导出；先校验再修改界面。"), this));
    auto *form = new QFormLayout;
    name = new QLineEdit(tr("模拟设备"), this);
    name->setMaxLength(80);
    interval = new QSpinBox(this);
    interval->setRange(100, 60000);
    interval->setValue(1000);
    interval->setSuffix(tr(" ms"));
    form->addRow(tr("名称"), name);
    form->addRow(tr("采样间隔"), interval);
    layout->addLayout(form);
    auto *row = new QHBoxLayout;
    auto *save = new QPushButton(tr("保存 INI"), this);
    auto *import = new QPushButton(tr("导入 JSON"), this);
    auto *exportButton = new QPushButton(tr("导出 JSON"), this);
    for (auto *button : {save, import, exportButton}) row->addWidget(button);
    layout->addLayout(row);
    status = new QLabel(this);
    status->setWordWrap(true);
    layout->addWidget(status);
    layout->addStretch();
    QSettings settings(DemoHelpers::dataPath("configuration.ini"), QSettings::IniFormat);
    QString error;
    bool intervalOk = false;
    const int storedInterval = settings.value("intervalMs", 1000).toInt(&intervalOk);
    const QJsonObject saved{{"name", settings.value("name", name->text()).toString()},
        {"intervalMs", intervalOk ? QJsonValue(storedInterval) : QJsonValue(-1)}};
    if (settings.status() != QSettings::NoError || !applyJson(saved, &error))
        status->setText(tr("配置恢复失败，保留默认值：%1").arg(error));
    else status->setText(tr("配置路径：%1").arg(settings.fileName()));
    connect(save, &QPushButton::clicked, this, [this] { saveSettings(); });
    connect(import, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("导入配置"), QString(), tr("JSON (*.json)"));
        if (path.isEmpty()) return;
        QString text, error;
        if (!DemoHelpers::readUtf8(path, &text, &error, 64 * 1024)) { status->setText(error); return; }
        QJsonParseError parse;
        const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &parse);
        if (parse.error != QJsonParseError::NoError || !document.isObject()) {
            status->setText(tr("配置必须是有效 JSON 对象：%1").arg(parse.errorString())); return;
        }
        status->setText(applyJson(document.object(), &error) ? tr("导入成功；点击保存 INI 后才持久化。") : error);
    });
    connect(exportButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("导出配置"), QString(), tr("JSON (*.json)"));
        if (path.isEmpty()) return;
        QString error;
        status->setText(DemoHelpers::writeUtf8(path, QString::fromUtf8(QJsonDocument(configuration()).toJson()), &error)
            ? tr("已导出 JSON。") : error);
    });
}

bool ConfigDemo::applyJson(const QJsonObject &object, QString *error)
{
    const QJsonValue n = object.value("name");
    const QJsonValue i = object.value("intervalMs");
    const QString candidate = n.isUndefined() ? tr("模拟设备") : n.toString();
    const double milliseconds = i.isUndefined() ? 1000 : i.toDouble(-1);
    if ((!n.isUndefined() && !n.isString()) || candidate.trimmed().isEmpty() || candidate.size() > 80
        || (!i.isUndefined() && !i.isDouble()) || !std::isfinite(milliseconds)
        || milliseconds < 100 || milliseconds > 60000 || std::floor(milliseconds) != milliseconds) {
        *error = tr("名称须为 1～80 个字符；intervalMs 须为 100～60000 的整数。");
        return false;
    }
    name->setText(candidate);
    interval->setValue(int(milliseconds));
    return true;
}

QJsonObject ConfigDemo::configuration() const
{
    return QJsonObject{{"name", name->text()}, {"intervalMs", interval->value()}};
}

bool ConfigDemo::saveSettings()
{
    QString error;
    if (!applyJson(configuration(), &error)) { status->setText(error); return false; }
    QSettings settings(DemoHelpers::dataPath("configuration.ini"), QSettings::IniFormat);
    settings.setValue("name", name->text());
    settings.setValue("intervalMs", interval->value());
    settings.sync();
    const bool ok = settings.status() == QSettings::NoError;
    status->setText(ok ? tr("INI 已保存，重新启动后恢复。") : tr("INI 写入失败，请检查目录和权限。"));
    return ok;
}
```

## 本项目复用的代码

- [common/demohelpers.h](../../advanced/common/demohelpers.h)

- [common/demohelpers.cpp](../../advanced/common/demohelpers.cpp)


## 官方阅读入口

- [Qt 官方文档 1](https://doc.qt.io/qt-6/qsettings.html)

- [Qt 官方文档 2](https://doc.qt.io/qt-6/qjsondocument.html)
