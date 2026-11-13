#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>
#include <QColor>

class QWidget;
class QPaintEvent;
class QResizeEvent;

/**
 * 带行号显示的文本编辑控件（选做功能）
 * 参考 Qt 官方 Code Editor 示例：左侧行号区 + 当前行高亮
 */
class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    void setLineNumbersVisible(bool visible);
    bool lineNumbersVisible() const { return m_lineNumbersVisible; }

    // 编辑器背景色（同时联动行号区与当前行高亮，保证对比度）
    void setEditorBackground(const QColor &color);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect &rect, int dy);

private:
    QWidget *m_lineNumberArea;
    bool m_lineNumbersVisible = true;
    QColor m_background;
    QColor m_numberAreaBackground;
    QColor m_numberColor;
    QColor m_currentLineColor;
};

#endif // CODEEDITOR_H
