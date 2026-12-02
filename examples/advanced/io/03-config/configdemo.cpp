#include "configdemo.h"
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
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringDecoder>
#else
#include <QTextCodec>
#endif

namespace {
/** @brief 获取学习数据路径并创建父目录；name 为文件名；返回绝对路径，失败返回空串；仅在 GUI 线程调用。 */
QString dataPath(const QString &name)
{
    // 测试和截图通过环境变量隔离数据，正常运行写入应用数据目录。
    QString directory = qEnvironmentVariable("LEARN_ADVANCED_DATA_DIR");
    if (directory.isEmpty())
        directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory))
        return QString();
    return QDir(directory).absoluteFilePath(name);
}

/** @brief 有界读取 UTF-8 文本；path 为文件路径，text/error 接收结果；成功返回 true；不修改原文件。 */
bool readUtf8(const QString &path, QString *text, QString *error, qint64 limit)
{
    // 本页只读取普通文件，避免在 GUI 线程打开设备或等待命名管道数据。
    if (!QFileInfo(path).isFile()) {
        *error = QStringLiteral("请选择已存在的普通文本文件。");
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    if (limit < 0 || file.size() > limit) {
        *error = QStringLiteral("文件超过本示例的大小限制。");
        return false;
    }
    QByteArray bytes = file.read(limit + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() > limit) {
        *error = QStringLiteral("读取失败或文件在读取期间超过大小限制。");
        return false;
    }
    if (bytes.startsWith("\xEF\xBB\xBF"))
        bytes.remove(0, 3);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // 整个文件一次解码；Stateless 也将文件末尾不完整的 UTF-8 序列视为错误。
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder.decode(bytes);
    const bool invalid = decoder.hasError();
#else
    QTextCodec::ConverterState state;
    const QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
    const bool invalid = state.invalidChars != 0 || state.remainingChars != 0;
#endif
    if (invalid || decoded.contains(QChar::Null)) {
        *error = QStringLiteral("只接受有效 UTF-8 文本，不接受含 NUL 的二进制文件。");
        return false;
    }
    *text = decoded;
    return true;
}

/** @brief 原子写入 UTF-8；path/text 为目标和正文，error 接收失败原因；成功返回 true；不启用直接覆盖回退。 */
bool writeUtf8(const QString &path, const QString &text, QString *error)
{
    QSaveFile file(path);
    const QByteArray bytes = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}
}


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
    QSettings settings(dataPath("configuration.ini"), QSettings::IniFormat);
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
        if (!readUtf8(path, &text, &error, 64 * 1024)) { status->setText(error); return; }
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
        status->setText(writeUtf8(path, QString::fromUtf8(QJsonDocument(configuration()).toJson()), &error)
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
    QSettings settings(dataPath("configuration.ini"), QSettings::IniFormat);
    settings.setValue("name", name->text());
    settings.setValue("intervalMs", interval->value());
    settings.sync();
    const bool ok = settings.status() == QSettings::NoError;
    status->setText(ok ? tr("INI 已保存，重新启动后恢复。") : tr("INI 写入失败，请检查目录和权限。"));
    return ok;
}
