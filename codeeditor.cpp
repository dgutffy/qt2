#include "codeeditor.h"

#include <QPainter>
#include <QTextBlock>
#include <QResizeEvent>

namespace {

// 行号区占位控件：把绘制工作交回 CodeEditor
class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(CodeEditor *editor) : QWidget(editor), m_editor(editor) {}

    QSize sizeHint() const override
    {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor *m_editor;
};

} // namespace

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
{
    m_background = palette().color(QPalette::Base);
    m_numberAreaBackground = QColor(240, 240, 240);
    m_numberColor = QColor(120, 120, 120);
    m_currentLineColor = QColor(232, 242, 254);

    m_lineNumberArea = new LineNumberArea(this);

    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged,
            this, &CodeEditor::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int CodeEditor::lineNumberAreaWidth() const
{
    if (!m_lineNumbersVisible)
        return 0;

    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }

    // 与 Qt 示例一致：左右各留 3px，每个数字宽度按字体 "9" 计算
    return 6 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::setLineNumbersVisible(bool visible)
{
    if (m_lineNumbersVisible == visible)
        return;

    m_lineNumbersVisible = visible;
    m_lineNumberArea->setVisible(visible);
    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), m_numberAreaBackground);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.setPen(m_numberColor);
            painter.drawText(0, top, m_lineNumberArea->width() - 4,
                             fontMetrics().height(),
                             Qt::AlignRight, number);
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::setEditorBackground(const QColor &color)
{
    m_background = color;

    // 根据背景亮度自动选择行号区/行号/当前行颜色，避免“白底白字”
    const bool dark = color.lightness() < 128;
    m_numberAreaBackground = dark ? color.lighter(130) : color.darker(105);
    m_numberColor = dark ? QColor(200, 200, 200) : QColor(120, 120, 120);
    m_currentLineColor = dark ? color.lighter(120) : QColor(232, 242, 254);

    QPalette pal = palette();
    pal.setColor(QPalette::Base, color);
    pal.setColor(QPalette::Text, dark ? Qt::white : QColor(30, 30, 30));
    setPalette(pal);
    setStyleSheet(QString("QPlainTextEdit { background-color: %1; }").arg(color.name()));

    m_lineNumberArea->update();
    highlightCurrentLine();
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);

    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(),
                                       lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::updateLineNumberAreaWidth(int /*newBlockCount*/)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::highlightCurrentLine()
{
    // 只用重绘方式画当前行背景，避免 ExtraSelection 覆盖字符格式（字体颜色会被吃掉）
    if (!isReadOnly())
        viewport()->update();
}

void CodeEditor::paintEvent(QPaintEvent *event)
{
    // 先画当前行底色，再交给基类绘制文本，文本的字体颜色/背景色不受影响
    if (!isReadOnly()) {
        QPainter painter(viewport());
        QTextBlock block = textCursor().block();
        QRectF r = blockBoundingGeometry(block).translated(contentOffset());
        painter.fillRect(QRectF(0, r.top(), viewport()->width(), r.height()),
                         m_currentLineColor);
    }
    QPlainTextEdit::paintEvent(event);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}
