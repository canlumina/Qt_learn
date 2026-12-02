#ifndef TEXTFILEDEMO_H
#define TEXTFILEDEMO_H
#include <QWidget>
class QLabel;
class QPlainTextEdit;

/**
 * @brief 提供打开、编辑和保存功能的 UTF-8 纯文本编辑器
 *
 * QPlainTextEdit 负责界面编辑，其 QTextDocument 记录修改状态。
 * currentPath 记录最近一次成功打开或保存的路径，空路径表示未命名文档。
 * 窗口通过 Qt 的父子对象机制管理子控件的生命周期。
 */
class TextFileDemo : public QWidget {
    Q_OBJECT
public:
    /**
     * @brief 创建子控件、布局，并连接按钮与编辑操作
     * @param parent 父窗口，为 nullptr 时创建顶层窗口
     * @note 构造函数无返回值。在 GUI 线程创建，子控件由本窗口管理。
     */
    explicit TextFileDemo(QWidget *parent = nullptr);

    /**
     * @brief 读取文件，校验成功后替换当前正文
     * @param path 要打开的普通文本文件路径
     * @return 成功返回 true。失败返回 false，保留原正文、路径和修改状态。
     * @note 本函数同步读文件。交互入口应先调用 canClose() 处理未保存修改。
     */
    bool loadFile(const QString &path);

    /**
     * @brief 将编辑器中的全文编码为 UTF-8 后保存
     * @param path 保存目标路径，由调用方提供
     * @return 文件提交成功返回 true。失败返回 false，并保留现有修改状态。
     * @note 成功后更新当前路径并清除修改标记。在 GUI 线程调用。
     */
    bool saveFile(const QString &path);

    /**
     * @brief 判断能否离开当前文档，必要时询问如何处理未保存修改
     * @return 无修改、保存成功或选择丢弃时返回 true。取消或保存失败时返回 false。
     * @note 无参数。可能弹出模态窗口，应在 GUI 线程调用。
     */
    bool canClose();
protected:
    /**
     * @brief 响应窗口关闭请求，在离开前处理未保存修改
     * @param event Qt 传入的关闭事件，通过 accept() 或 ignore() 回复
     * @note 无返回值。忽略事件时，窗口保持打开，可继续编辑或重试保存。
     */
    void closeEvent(QCloseEvent *event) override;
private:
    /**
     * @brief 获取保存路径并调用 saveFile()
     * @param saveAs 为 true 时总是询问新路径，为 false 时优先使用当前路径
     * @return 保存成功返回 true。取消选择或写入失败时返回 false。
     * @note 取消路径选择时，不会调用 saveFile()。
     */
    bool saveCurrent(bool saveAs = false);

    /**
     * @brief 按当前路径和 QTextDocument 的修改状态刷新路径标签
     * @note 无参数、无返回值。此函数只刷新显示。
     */
    void updateCaption();

    QPlainTextEdit *editor;  // 编辑正文，通过 document() 获得修改状态。
    QLabel *caption;        // 显示当前路径或“未命名文档”，有修改时添加 *。
    QLabel *status;         // 显示最近一次打开或保存的结果。
    QString currentPath;    // 当前文件路径，首次保存前可为空。
};
#endif
