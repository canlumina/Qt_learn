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
