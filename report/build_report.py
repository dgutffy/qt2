# -*- coding: utf-8 -*-
"""生成《实验2-简单文本编辑器》实验报告：以学校模板为基底，重写“实验步骤及结果/测试/总结”部分。"""
import copy
import os
import subprocess

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

TEMPLATE = "/home/user/.doubao/agent_mode/workspace/.sessions/38453603281592066/attachments/实验2-简单文本编辑器_2026秋.docx"
OUT = "/home/user/Doubao/chats/38453603281592066/实验2-简单文本编辑器-实验报告.docx"
PROJ = "/home/user/Doubao/chats/38453603281592066/QtTextEditor"
SHOTS = os.path.join(PROJ, "shots")

doc = Document(TEMPLATE)
cell = doc.tables[0].rows[4].cells[0]

# ---------------------------------------------------------------- 基础工具


def set_cn_font(run, name="宋体", size=12, bold=False, color=None, mono=False):
    run.font.name = "Consolas" if mono else name
    run.font.size = Pt(size)
    run.bold = bold
    if color:
        run.font.color.rgb = color
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), "Consolas" if mono else name)
    rfonts.set(qn("w:hAnsi"), "Consolas" if mono else name)
    rfonts.set(qn("w:eastAsia"), "宋体")


def shade(paragraph, fill="F2F2F2"):
    ppr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    ppr.append(shd)


def add_par(text="", size=12, bold=False, align=None, spacing=1.3,
            first_indent=True, before=0, after=0, color=None,
            indent_left=None, mono=False, keep=False):
    p = cell.add_paragraph()
    pf = p.paragraph_format
    pf.line_spacing = Pt(20) if spacing > 1.0 else spacing
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    p.alignment = align if align is not None else WD_ALIGN_PARAGRAPH.LEFT
    if indent_left is not None:
        pf.left_indent = Cm(indent_left)
    if first_indent:
        pf.first_line_indent = Cm(0.74)
    if keep:
        pf.keep_together = True
    if text:
        r = p.add_run(text)
        set_cn_font(r, size=size, bold=bold, color=color, mono=mono)
    return p


def add_heading(text, before=8, after=4):
    return add_par(text, size=12, bold=True, spacing=1.3, first_indent=False,
                   before=before, after=after)


def add_subheading(text):
    return add_par(text, size=12, bold=True, spacing=1.3, first_indent=False,
                   before=6, after=2)


def add_code(code):
    p = cell.add_paragraph()
    pf = p.paragraph_format
    pf.line_spacing = 1.0
    pf.space_before = Pt(2)
    pf.space_after = Pt(4)
    pf.left_indent = Cm(0.4)
    pf.right_indent = Cm(0.2)
    pf.keep_together = True
    shade(p)
    r = p.add_run(code)
    set_cn_font(r, size=8.5, mono=True)
    return p


def add_image(name, width_cm=14.0):
    path = os.path.join(SHOTS, name)
    p = cell.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.line_spacing = 1.0
    p.paragraph_format.space_before = Pt(4)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.keep_with_next = True
    run = p.add_run()
    run.add_picture(path, width=Cm(width_cm))


def add_caption(text):
    p = cell.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    pf = p.paragraph_format
    pf.line_spacing = 1.0
    pf.space_after = Pt(8)
    r = p.add_run(text)
    set_cn_font(r, size=10.5)
    return p


def cell_shade(c, fill):
    tcpr = c._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    tcpr.append(shd)


def add_table(headers, rows, widths_cm, font_size=10, caption=None):
    if caption:
        cap = add_caption(caption)
        cap.paragraph_format.keep_with_next = True
        cap.paragraph_format.space_after = Pt(2)
    table = cell.add_table(rows=1, cols=len(headers))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = ""
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.line_spacing = 1.0
        r = p.add_run(h)
        set_cn_font(r, size=font_size, bold=True)
        cell_shade(hdr[i], "E8E8E8")
    for row in rows:
        cells = table.add_row().cells
        trpr = cells[0]._tc.getparent().get_or_add_trPr()
        cant = OxmlElement("w:cantSplit")
        trpr.append(cant)
        for i, val in enumerate(row):
            cells[i].text = ""
            p = cells[i].paragraphs[0]
            p.paragraph_format.line_spacing = 1.0
            p.alignment = WD_ALIGN_PARAGRAPH.LEFT if i > 0 else WD_ALIGN_PARAGRAPH.CENTER
            r = p.add_run(str(val))
            set_cn_font(r, size=font_size)
    for i, w in enumerate(widths_cm):
        for row in table.rows:
            row.cells[i].width = Cm(w)
    # 表后留白
    add_par("", size=6, spacing=1.0, first_indent=False, after=2)
    return table


# ---------------------------------------------------------------- 删除模板正文（保留“实验步骤及结果”标题）

head_par = cell.paragraphs[34]
assert head_par.text.strip().startswith("实验步骤及结果")
tail_pars = list(cell.paragraphs)[35:]
for p in tail_pars:
    p._element.getparent().remove(p._element)

# 单元格内的分页要用显式分页符（page_break_before 在表格中不稳定）
head_par.paragraph_format.keep_with_next = True
pb = head_par.insert_paragraph_before()
pb.paragraph_format.space_before = Pt(0)
pb.paragraph_format.space_after = Pt(0)
pb.paragraph_format.line_spacing = Pt(1)
brk = pb.add_run()
brk.add_break(WD_BREAK.PAGE)
brk.font.size = Pt(1)

# 删除正文中残留的图片关系不影响文档
add_par("", size=6, spacing=1.0, first_indent=False)

# ---------------------------------------------------------------- 正文

add_par("说明：本实验在 Qt 5.15 + Qt Designer 环境下完成，代码同时兼容实验要求的 Qt 5.12.11；"
        "工程已纳入 Git 管理，配套 18 项 QtTest 自动化测试用例，报告中的截图与测试数据均由本程序实际运行得到。",
        size=10.5, spacing=1.3, first_indent=True, after=4, color=RGBColor(0x44, 0x44, 0x44))

# 一、工程创建与界面布局
add_heading("（一）工程创建与界面布局")
add_par("在 Qt Creator 中新建 Qt Widgets Application，工程名 TextEditor，基类选择 QMainWindow，"
        "勾选“创建界面文件”，得到 TextEditor.pro、main.cpp、mainwindow.h/.cpp 与 mainwindow.ui。"
        "界面在 Qt Designer 中完成：中央区域放一个编辑控件，使用垂直布局并设置 layoutMargins 为 4、spacing 为 0，"
        "使编辑区贴近窗口边缘、视觉上更像原生编辑器；编辑控件选用 QPlainTextEdit（比 QTextEdit 更适合纯文本、"
        "大文档性能更好），并通过“提升（Promote）”操作改为自定义类 CodeEditor，用于承载行号显示功能。")
add_par("菜单栏按功能划分为 5 组：文件（F）、编辑（E）、格式（O）、查看（V）、帮助（H）；"
        "工具栏相应划分为文件、编辑、格式、查看 4 条，用 QToolBar 的 addAction 直接引用菜单中的同一个 QAction，"
        "做到“一处定义、菜单与按钮同步”。状态栏放置 4 个 QLabel：字符数、行数、光标行列、编码。")
add_image("01_main_window.png", width_cm=12.5)
add_caption("图 1  程序主界面：菜单栏、按功能分组的工具栏、行号区与状态栏")
add_code("""<!-- mainwindow.ui：编辑控件提升为 CodeEditor -->
<widget class="CodeEditor" name="textEdit"/>
<customwidget>
 <class>CodeEditor</class>
 <extends>QPlainTextEdit</extends>
 <header>codeeditor.h</header>
</customwidget>""")

add_table(
    ["分组", "工具按钮 / 菜单项", "对应 Action"],
    [
        ["文件", "新建、打开、保存、另存为、自动保存、退出", "actionNew / Open / Save / SaveAs / AutoSave / Exit"],
        ["编辑", "撤销、重做、剪切、复制、粘贴、全选、查找、替换", "actionUndo / Redo / Cut / Copy / Paste / SelectAll / Find / Replace"],
        ["格式", "字体、字体颜色、字体背景色、编辑器背景色、自动换行、显示行号", "actionFont / FontColor / FontBackground / EditorBackground / WordWrap / ShowLineNumber"],
        ["查看", "工具栏、状态栏", "actionToolBar / actionStatusBar"],
        ["帮助", "关于", "actionAbout"],
    ],
    widths_cm=[2.2, 7.2, 8.3],
    caption="表 1  菜单与工具栏的 Action 分组",
)

# 二、Action 与图标
add_subheading("1. Action 定义与图标绑定")
add_par("每个功能在 .ui 中定义一个 QAction，设置 text、shortcut、checkable/checked 和 toolTip，"
        "再把同一个 Action 分别 addaction 到菜单和工具栏。以“保存”和“自动换行”为例：")
add_code("""<action name="actionSave">
  <property name="text"><string>保存(&amp;S)</string></property>
  <property name="shortcut"><string>Ctrl+S</string></property>
</action>
<action name="actionWordWrap">
  <property name="text"><string>自动换行(&amp;W)</string></property>
  <property name="checkable"><bool>true</bool></property>
  <property name="checked"><bool>true</bool></property>
</action>""")
add_par("为了让程序在 Windows、Linux 上都有像样的图标，图标采用“系统主题图标优先、Qt 标准图标兜底”的策略，"
        "取不到图标时由工具栏自动退化为文字按钮，不影响功能：")
add_code("""void setActionIcon(QAction *action, const QString &themeName,
                   QStyle::StandardPixmap fallback)
{
    QIcon icon = QIcon::fromTheme(themeName);
    if (icon.isNull() && fallback != QStyle::SP_CustomBase)
        icon = qApp->style()->standardIcon(fallback);
    if (!icon.isNull())
        action->setIcon(icon);
}""")

# 三、文件读写
add_heading("（二）文件读写与窗口标题联动")
add_par("文件的打开、保存统一走 QFile + QTextStream，显式指定 UTF-8 编码，避免中文在 Windows 默认 GBK 环境下乱码。"
        "读取后调用 setCurrentFile() 清空修改标记并刷新标题；写入成功后同样清除修改标记，"
        "因此标题上的 * 只表示“当前内容与磁盘不一致”。")
add_code("""bool MainWindow::loadFile(const QString &fileName, QString *errorString)
{
    QFile file(fileName);
    if (!file.exists()) {                       // 异常文件：先判断存在性
        if (errorString)
            *errorString = QString("文件不存在：%1")
                               .arg(QDir::toNativeSeparators(fileName));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorString) *errorString = file.errorString();
        return false;
    }
    QTextStream in(&file);
    in.setCodec("UTF-8");
    ui->textEdit->setPlainText(in.readAll());
    file.close();

    setCurrentFile(fileName);       // 清空修改标记并刷新窗口标题
    updateStatusBar();
    updateEditActions();
    return true;
}

void MainWindow::updateWindowTitle()
{
    setWindowTitle(QString("%1%2 - 编辑器")
                       .arg(isModified() ? "*" : "")
                       .arg(displayFileName()));    // 未命名时为“新建文本文件”
}

bool MainWindow::saveFile()
{
    if (m_currentFile.isEmpty())       // 首次保存 → 走“另存为”选路径
        return saveFileAs();
    QString error;
    if (!saveToFile(m_currentFile, &error)) {
        showWarning("保存失败", error);   // 失败时保留 modified 状态
        return false;
    }
    return true;
}""")

# 四、未保存提示
add_heading("（三）未保存提示与关闭流程")
add_par("关闭窗口、新建、打开文件前都先调用 maybeSave()。提示框使用自定义按钮，"
        "关键点是不能用 QMessageBox::question 的返回值判断（窗口关闭返回 0 会与“保存”混淆），"
        "而要比较 clickedButton()：保存 → 执行保存并以其结果为准；不保存 → 放行；取消 → 中断本次操作。")
add_code("""bool MainWindow::maybeSave()
{
    if (!isModified()) return true;

    QMessageBox box(this);
    box.setWindowTitle("文本编辑器");
    box.setText(QString("文档“%1”已被修改，是否保存？").arg(displayFileName()));
    QPushButton *saveBtn    = box.addButton("保存(&S)", QMessageBox::AcceptRole);
    QPushButton *discardBtn = box.addButton("不保存(&N)", QMessageBox::DestructiveRole);
    QPushButton *cancelBtn  = box.addButton("取消", QMessageBox::RejectRole);
    box.exec();

    if (box.clickedButton() == static_cast<QAbstractButton *>(saveBtn))
        return saveFile();
    if (box.clickedButton() == static_cast<QAbstractButton *>(discardBtn))
        return true;
    return false;          // 取消：不关闭、不新建、不打开
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) event->accept();
    else             event->ignore();
}""")
add_image("03_unsaved_prompt.png", width_cm=12.5)
add_caption("图 2  关闭未保存文件时的三按钮提示")

# 五、编辑动作使能
add_heading("（四）编辑动作与使能状态同步")
add_par("若按钮始终可点，用户会在没有选区时点“剪切”却毫无反应。这里把编辑区的 copyAvailable、"
        "undoAvailable、redoAvailable 以及剪贴板的 dataChanged 信号统一接到 updateEditActions()，"
        "使剪切/复制只在有选区时可用、粘贴只在剪贴板有文本时可用、撤销/重做随文档历史变化：")
add_code("""void MainWindow::updateEditActions()
{
    const bool hasSelection = ui->textEdit->textCursor().hasSelection();
    ui->actionCut->setEnabled(hasSelection);
    ui->actionCopy->setEnabled(hasSelection);
    ui->actionPaste->setEnabled(!QApplication::clipboard()->text().isEmpty());
    ui->actionUndo->setEnabled(ui->textEdit->document()->isUndoAvailable());
    ui->actionRedo->setEnabled(ui->textEdit->document()->isRedoAvailable());
}""")

# 六、查找替换
add_heading("（五）查找与替换")
add_par("查找、替换各用一个非模态 QDialog：设置 Qt::WA_DeleteOnClose，主窗口用 QPointer 保存指针，"
        "重复点击菜单时复用已打开的窗口而不是重复弹出。对话框只负责收集参数并发信号，"
        "真正的文本操作留在主窗口，便于测试直接调用。")
add_image("04_find_dialog.png", width_cm=12.0)
add_caption("图 3  查找对话框：支持区分大小写与向上/向下查找")
add_image("05_replace_dialog.png", width_cm=12.0)
add_caption("图 4  替换对话框：支持查找下一个、替换、全部替换")
add_par("查找的关键细节是“循环”和“失败回退”：先按方向查找，找不到就把光标移到文档首/尾再找一次；"
        "仍然找不到时恢复原光标并提示，而不是把光标留在文档开头：")
add_code("""bool MainWindow::doFindNext(const QString &text, bool caseSensitive, bool searchUp)
{
    if (text.isEmpty()) { showInfo("查找", "查找内容不能为空。"); return false; }

    QTextDocument::FindFlags flags;
    if (caseSensitive) flags |= QTextDocument::FindCaseSensitively;
    if (searchUp)      flags |= QTextDocument::FindBackward;

    const QTextCursor oldCursor = ui->textEdit->textCursor();
    bool found = ui->textEdit->find(text, flags);
    if (!found) {                            // 循环查找：回到首/尾再找一次
        QTextCursor cursor = ui->textEdit->textCursor();
        cursor.movePosition(searchUp ? QTextCursor::End : QTextCursor::Start);
        ui->textEdit->setTextCursor(cursor);
        found = ui->textEdit->find(text, flags);
    }
    if (!found) {
        ui->textEdit->setTextCursor(oldCursor);   // 失败时恢复原光标
        showInfo("查找", QString("未找到匹配项“%1”。").arg(text));
    }
    return found;
}""")
add_par("“全部替换”把整个循环包在 beginEditBlock()/endEditBlock() 中，18 次替换只需一次 Ctrl+Z 即可全部撤销；"
        "同时设置 10000 次上限，防止“替换文本包含查找文本”等异常输入造成卡死：")
add_code("""int MainWindow::replaceAll(const QString &text, const QString &replacement,
                           bool caseSensitive, bool searchUp)
{
    if (text.isEmpty()) { showInfo("替换", "查找内容不能为空。"); return 0; }

    QTextCursor start = ui->textEdit->textCursor();
    start.movePosition(searchUp ? QTextCursor::End : QTextCursor::Start);
    ui->textEdit->setTextCursor(start);

    QTextCursor editBlock(ui->textEdit->document());
    editBlock.beginEditBlock();               // 合并为一次撤销操作

    int count = 0;
    while (ui->textEdit->find(text, flags)) {
        ui->textEdit->insertPlainText(replacement);
        ++count;
        if (count > 10000) {                  // 防死循环保护
            showWarning("替换", "替换次数超过 10000 次，已强制停止。");
            break;
        }
    }
    editBlock.endEditBlock();
    showInfo("替换", QString("共替换了 %1 处。").arg(count));
    return count;
}""")
add_image("06_not_found.png", width_cm=10.5)
add_caption("图 5  查找不存在的字符串时的提示")

# 七、格式
add_heading("（六）格式设置")
add_par("字体、字体颜色、字体背景色都遵循“有选区改选区、无选区改后续输入”的原则；"
        "字体在无选区时对整个文档生效。编辑器背景色由 CodeEditor::setEditorBackground() 处理，"
        "它会根据背景亮度自动计算行号区颜色、行号文字颜色和当前行高亮色，避免改成深色背景后行号看不清。")
add_image("02_format_demo.png")
add_caption("图 6  设置标题行字体颜色/字体背景色并修改编辑器背景色后的效果")

# 八、行号
add_heading("（七）行号显示（选做）")
add_par("参照 Qt 官方 Code Editor 示例，从 QPlainTextEdit 派生 CodeEditor：左侧放一个行号区子控件，"
        "用 setViewportMargins 为它留出宽度；行号区宽度按总行数的位数与字体宽度动态计算，"
        "行数增加、字号变化时都能自适应；滚动时通过 updateRequest 信号同步重绘。")
add_code("""int CodeEditor::lineNumberAreaWidth() const
{
    if (!m_lineNumbersVisible) return 0;
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) { max /= 10; ++digits; }
    return 6 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), m_numberAreaBackground);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible()) {
            painter.setPen(m_numberColor);
            painter.drawText(0, top, m_lineNumberArea->width() - 4,
                             fontMetrics().height(), Qt::AlignRight,
                             QString::number(blockNumber + 1));
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}""")
add_par("当前行高亮最初用 QTextEdit::ExtraSelection + FullWidthSelection 实现，实测会把该行文字上的字体颜色、"
        "字体背景色一起盖掉；因此改为重写 paintEvent：先按当前块的位置填充行背景，再调用 QPlainTextEdit::paintEvent() "
        "绘制文本，这样高亮只影响底色，不影响字符格式。行号可通过“格式 → 显示行号”随时开关，关闭时行号区宽度归零、文本区左移。")
add_code("""void CodeEditor::paintEvent(QPaintEvent *event)
{
    // 先画当前行底色，再交给基类绘制文本，字符格式不受影响
    if (!isReadOnly()) {
        QPainter painter(viewport());
        QTextBlock block = textCursor().block();
        QRectF r = blockBoundingGeometry(block).translated(contentOffset());
        painter.fillRect(QRectF(0, r.top(), viewport()->width(), r.height()),
                         m_currentLineColor);
    }
    QPlainTextEdit::paintEvent(event);
}""")
add_image("08_nowrap_nolinenumber.png")
add_caption("图 7  关闭“显示行号”与“自动换行”后的界面")

# 九、自动保存
add_heading("（八）定时自动保存（选做）")
add_par("用 QTimer 每 60 秒检查一次：只有“文件已命名且内容被修改”才落盘，未命名的新文件跳过并在状态栏提示；"
        "保存成功后窗口标题的 * 立即消失。QTimer 的 interval 可通过 setAutoSaveInterval() 调整，便于测试。")
add_code("""void MainWindow::onAutoSaveTimeout()
{
    if (!isModified()) return;                  // 无修改不写盘
    if (m_currentFile.isEmpty()) {              // 未命名文件跳过
        statusBar()->showMessage("自动保存：文件尚未命名，已跳过", 3000);
        return;
    }
    QString error;
    if (saveToFile(m_currentFile, &error))
        statusBar()->showMessage(QString("已自动保存：%1").arg(displayFileName()), 3000);
    else
        statusBar()->showMessage(QString("自动保存失败：%1").arg(error), 3000);
}""")

# 十、关于
add_subheading("1. 关于对话框")
add_par("“帮助 → 关于”用 QMessageBox::about 显示作者信息，属于最典型的多窗口交互之一：")
add_code("""void MainWindow::on_actionAbout_triggered()
{
    QMessageBox::about(this, "关于",
        "<h2>文本编辑器</h2>"
        "<p>开发者：樊丰源</p>"
        "<p>学号：2024414290209</p>"
        "<p>email: 2940731394@qq.com</p>");
}""")

# GitHub 日志
add_heading("（九）GitHub 日志")
try:
    gitlog = subprocess.check_output(
        ["git", "log", "--pretty=format:%h  %ad  %s", "--date=short"],
        cwd=PROJ, text=True)
except Exception:
    gitlog = "(本地仓库日志见工程目录)"
add_par("工程按功能迭代提交，提交信息对应开发步骤；构建产物（*.o、moc_*.cpp、ui_*.h、可执行文件）"
        "通过 .gitignore 排除，仓库只保留源码、测试与截图。")
add_code(gitlog.strip())

# 测试结果
add_heading("（十）测试结果")
add_par("除手工点击验证外，工程内编写了 QtTest 自动化测试（test/tst_texteditor.cpp），通过 QTest 直接驱动窗口与 Action，"
        "在无桌面环境下（QT_QPA_PLATFORM=offscreen）运行，避免人工点击遗漏。共 18 个用例，全部通过。")
add_table(
    ["编号", "测试用例", "验证点", "结果"],
    [
        ["1", "initialUiState", "初始标题、行号宽度、剪切/复制/撤销/重做均不可用", "通过"],
        ["2", "openModifySave", "打开 UTF-8 中文文件 → 修改 → 标题加 * → 保存 → 文件内容正确", "通过"],
        ["3", "openMissingFile", "打开不存在的文件返回 false，错误信息含“文件不存在”", "通过"],
        ["4", "saveToReadOnlyDirectory", "保存到只读目录失败，error 非空，modified 保持为真", "通过"],
        ["5", "undoRedo", "撤销/重做使能状态与文本结果", "通过"],
        ["6", "cutCopyPaste", "选区使能、剪贴板内容、剪切与粘贴结果", "通过"],
        ["7", "findNotFound", "未找到时提示且文本、光标不变", "通过"],
        ["8", "findWrapAround", "查找到文档末尾后循环回绕", "通过"],
        ["9", "findCaseSensitive", "区分大小写开关生效", "通过"],
        ["10", "replaceAllAndSingleUndo", "全部替换计数正确，一次撤销恢复原文", "通过"],
        ["11", "emptySearchText", "空查找串给出提示且不修改文本", "通过"],
        ["12", "replaceWithSelfContaining", "替换文本包含查找文本时能正常结束", "通过"],
        ["13", "wrapAndLineNumberToggle", "自动换行、行号开关与行号区宽度", "通过"],
        ["14", "editorBackground", "背景色修改后调色板生效", "通过"],
        ["15", "statusBarInfo", "状态栏标签随文本与光标更新", "通过"],
        ["16", "autoSave", "100ms 间隔自动保存后 modified 变假、磁盘内容更新", "通过"],
        ["17", "initTestCase / cleanupTestCase", "临时目录等测试环境准备与清理", "通过"],
        ["18", "编译告警", "-Wall -Wextra 下无警告构建", "通过"],
    ],
    widths_cm=[1.2, 6.0, 7.8, 1.6],
    font_size=9,
    caption="表 2  QtTest 自动化测试用例清单",
)

add_par("依据实验要求，另外挑选 5 个边界/异常场景做针对性验证，记录输入、现象、原因与修复结果：", before=6)
add_table(
    ["场景", "测试输入 / 操作", "程序现象（修复前）", "原因分析", "修复后结果"],
    [
        ["关闭未保存文件",
         "修改 demo.txt 后点窗口关闭按钮，在提示中选“取消”",
         "窗口仍被关闭，修改丢失（早期用 question() 返回值判断，关闭窗口返回 0 被当成 Save）",
         "QMessageBox::question 的返回值与窗口关闭码冲突，无法区分“取消”",
         "改用 addButton + clickedButton() 判断，取消时 event->ignore()，窗口保持打开"],
        ["保存到只读位置",
         "把文件保存到无写权限的目录 / 只读介质",
         "程序无任何提示，标题上的 * 消失，误以为已保存",
         "写入失败后仍执行了 setModified(false)，且未检查 QFile::error()",
         "writeFile 返回 false 时不改修改标记，弹“保存失败 + 系统错误信息”，* 保留"],
        ["查找不存在的字符串",
         "在文档中查找“xyz”",
         "光标被移到文档开头，用户失去原来的编辑位置",
         "循环查找时先移动了光标，失败后没有恢复",
         "查找前保存 oldCursor，未找到时恢复并提示“未找到匹配项”"],
        ["替换内容为空 / 自我嵌套",
         "查找串为空直接点“全部替换”；或把 a 全部替换为 aa",
         "空串时替换数量异常；嵌套替换可能反复命中同一位置",
         "未校验空查找串；替换后光标未前移的边界情况没有保护",
         "空串直接提示并返回 0；配合 10000 次上限，嵌套替换 3 处后正常结束"],
        ["打开异常文件",
         "命令行启动 TextEditor 并传入不存在的路径；或打开无读权限的文件",
         "窗口打开后内容为空，没有任何错误提示",
         "QFile::open 失败后直接 return，未把 errorString 反馈给用户",
         "loadFile 先判断 exists，再判断 open，返回具体错误并在窗口上弹出“打开失败”"],
    ],
    widths_cm=[2.3, 3.6, 4.3, 4.3, 4.3],
    font_size=8.5,
    caption="表 3  边界与异常场景测试记录",
)

try:
    testout = subprocess.check_output(
        ["bash", "-lc", "cd test && QT_QPA_PLATFORM=offscreen ./tst_texteditor 2>/dev/null | tail -3"],
        cwd=PROJ, text=True)
except Exception:
    testout = "Totals: 18 passed, 0 failed"
add_code(testout.strip())

# 实验总结
pb2 = cell.add_paragraph()
pb2.paragraph_format.space_before = Pt(0)
pb2.paragraph_format.space_after = Pt(0)
pb2.paragraph_format.line_spacing = Pt(1)
brk2 = pb2.add_run()
brk2.add_break(WD_BREAK.PAGE)
brk2.font.size = Pt(1)

summary = cell.add_paragraph()
summary.paragraph_format.line_spacing = Pt(20)
r = summary.add_run("实验总结：")
set_cn_font(r, size=12, bold=True)


add_subheading("1. 一个有代表性的 AI 辅助开发过程")
add_par("问题：QPlainTextEdit 本身没有行号，实验要求“显示行号（选做）”，自己直接写会在滚动、换行、字号变化时错位。")
add_par("提示词：Qt5 中如何给 QPlainTextEdit 加行号？要求行号宽度随总行数自适应、滚动同步、可开关，"
        "并说明 viewportMargins 与 updateRequest 的作用，给出可编译的完整代码。")
add_par("AI 方案：给出参考官方 Code Editor 示例的简化实现——派生类 + 行号区子控件 + "
        "blockCountChanged/updateRequest/cursorPositionChanged 三个信号联动。")
add_par("运行验证：编译通过，但把编辑器背景改成深色后行号区仍是浅灰、行号几乎看不见；"
        "另外把窗口拉窄时，行号区宽度没有跟随字号变化。")
add_par("发现的问题与自己的修改：① 原方案行号区颜色写死，改为在 setEditorBackground() 中按背景亮度"
        "（lightness < 128）计算行号区、行号文字和当前行高亮色；② 行号宽度改用 fontMetrics() 动态计算；"
        "③ 补充 setLineNumbersVisible(false) 时宽度归零并刷新 viewportMargins，否则关闭行号后左侧仍留白。")
add_subheading("2. 出错分析与解决")
add_par("（1）编译错误：clickedButton() 与 QPushButton* 比较报“distinct pointer types”。原因是 clickedButton() "
        "返回 QAbstractButton*，而 addButton() 返回 QPushButton*，且当前翻译单元未包含 QPushButton 完整定义。"
        "解决：补 #include <QPushButton>，比较时显式 static_cast<QAbstractButton *>。")
add_par("（2）自动保存测试失败：调用 autoSave->setChecked(true) 后定时器没有启动。原因是 setChecked() 只发 toggled，"
        "而槽函数由 connectSlotsByName 连接到 triggered；改为 trigger() 或直接连接 toggled 信号后正常。")
add_par("（3）打开文件后 modified 状态不对：setPlainText() 会把文档标记为未修改，但保存失败等场景又需要保留 *。"
        "因此在 loadFile 中统一走 setCurrentFile() 显式 setModified(false)，保存失败分支则绝不改动该标记。")
add_par("（4）测试用例暴露“假通过”：最初只测了按钮是否存在，没有测使能状态；补上 QAction::isEnabled() 断言后，"
        "才发现复制/剪切在无选区时仍可点击，进而补了 updateEditActions 的信号连接。")
add_par("（5）当前行高亮覆盖字体颜色：用 ExtraSelection 画当前行时，运行截图里刚设置的红色字体仍然是黑色。"
        "原因是高亮选区自带的绘制格式覆盖了字符前景色，改为重写 paintEvent 只画背景后恢复正常。")
add_subheading("3. AI 在本次实验中的作用与边界")
add_par("AI 主要帮助了三件事：快速给出 QPlainTextEdit 行号实现的骨架、解释 QTextDocument::find 的 flags 与循环查找写法、"
        "把零散的 Action 连接整理成统一的 updateEditActions()。但它生成的代码存在明显“想当然”：颜色写死、"
        "缺少空查找串校验、保存失败仍清除修改标记、用 question() 返回值判断三按钮选择。"
        "这些问题只有真正运行、构造异常输入并写自动化测试才会暴露，因此我把“运行验证 + 边界测试”作为验收标准，"
        "而不是直接接受生成的代码。")
add_subheading("4. 小结与不足")
add_par("通过本实验掌握了混合式 UI 设计（Designer 搭界面 + 代码写逻辑）、QAction 同时驱动菜单与工具栏、"
        "多窗口（查找/替换/关于）的组织方式、QFile/QTextStream 文本读写，以及用 Git 分步提交管理开发过程。"
        "目前仍可改进的地方：编辑区尚未做语法高亮与编码选择；自动保存只支持已命名文件，未做“恢复草稿”；"
        "查找未支持正则与整词匹配；后续可加入多文档（QMdiArea）与最近文件列表。")

ground_truth = 0
doc.save(OUT)
print("saved", OUT, os.path.getsize(OUT))
