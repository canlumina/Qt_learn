#ifndef ADVANCED_DEMOHELPERS_H
#define ADVANCED_DEMOHELPERS_H

#include <QString>
class QAbstractItemModel;

namespace DemoHelpers {
/** @brief 获取学习数据路径并创建父目录；name 为文件名；返回绝对路径，失败返回空串；仅在 GUI 线程调用。 */
QString dataPath(const QString &name);
/** @brief 有界读取 UTF-8 文本；path 为文件路径，text/error 接收结果；成功返回 true；不修改原文件。 */
bool readUtf8(const QString &path, QString *text, QString *error, qint64 limit = 2 * 1024 * 1024);
/** @brief 原子写入 UTF-8；path/text 为目标和正文，error 接收失败原因；成功返回 true；不启用直接覆盖回退。 */
bool writeUtf8(const QString &path, const QString &text, QString *error);
/** @brief 导出模型当前顺序的全部行列为带引用的 CSV；失败通过 error 返回；不改变模型。 */
bool exportCsv(const QString &path, const QAbstractItemModel *model, QString *error);
}
#endif
