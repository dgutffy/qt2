#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "codeeditor.h"
#include "finddialog.h"
#include "replacedialog.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QAbstractButton>
#include <QPushButton>
#include <QStyle>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>

namespace {

// 给 Action 设置图标：优先使用系统主题图标，取不到则退回 Qt 标准图标
void setActionIcon(QAction *action, const QString &themeName,
                   QStyle::StandardPixmap fallback)
{
    QIcon icon = QIcon::fromTheme(themeName);
    if (icon.isNull() && fallback != QStyle::SP_CustomBase)
        icon = qApp->style()->standardIcon(fallback);
    if (!icon.isNull())
        action->setIcon(icon);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_currentFile()
{
    ui->setupUi(this);

    // 行号默认显示，自动换行默认开启
    ui->textEdit->setLineNumbersVisible(ui->actionShowLineNumber->isChecked());
    ui->textEdit->setLineWrapMode(ui->actionWordWrap->isChecked()
                                  ? QPlainTextEdit::WidgetWidth
                                  : QPlainTextEdit::NoWrap);

    setupActions();
    setupStatusBar();
    setupFindReplaceDialogs();

    connect(ui->textEdit, &QPlainTextEdit::textChanged, this, &MainWindow::updateStatusBar);
    connect(ui->textEdit, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(ui->textEdit, &QPlainTextEdit::modificationChanged, this, &MainWindow::updateWindowTitle);
    connect(ui->textEdit, &QPlainTextEdit::copyAvailable, this, &MainWindow::updateEditActions);
    connect(ui->textEdit, &QPlainTextEdit::undoAvailable, this, &MainWindow::updateEditActions);
    connect(ui->textEdit, &QPlainTextEdit::redoAvailable, this, &MainWindow::updateEditActions);
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &MainWindow::updateEditActions);

    // 定时自动保存（选做）
    m_autoSaveTimer = new QTimer(this);
    m_autoSaveTimer->setInterval(60 * 1000);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::onAutoSaveTimeout);
    if (ui->actionAutoSave->isChecked())
        m_autoSaveTimer->start();

    setCurrentFile(QString());
    updateStatusBar();
    updateEditActions();
    statusBar()->showMessage(QString(), 0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupActions()
{
    // 文件
    setActionIcon(ui->actionNew, "document-new", QStyle::SP_FileIcon);
    setActionIcon(ui->actionOpen, "document-open", QStyle::SP_DialogOpenButton);
    setActionIcon(ui->actionSave, "document-save", QStyle::SP_DialogSaveButton);
    setActionIcon(ui->actionSaveAs, "document-save-as", QStyle::SP_DialogSaveButton);
    // 编辑
    setActionIcon(ui->actionUndo, "edit-undo", QStyle::SP_ArrowBack);
    setActionIcon(ui->actionRedo, "edit-redo", QStyle::SP_ArrowForward);
    setActionIcon(ui->actionCut, "edit-cut", QStyle::SP_CustomBase);
    setActionIcon(ui->actionCopy, "edit-copy", QStyle::SP_CustomBase);
    setActionIcon(ui->actionPaste, "edit-paste", QStyle::SP_CustomBase);
    setActionIcon(ui->actionFind, "edit-find", QStyle::SP_CustomBase);
    setActionIcon(ui->actionReplace, "edit-find-replace", QStyle::SP_CustomBase);
    // 格式
    setActionIcon(ui->actionFont, "preferences-desktop-font", QStyle::SP_FileDialogInfoView);
    setActionIcon(ui->actionFontColor, "format-text-color", QStyle::SP_CustomBase);
    setActionIcon(ui->actionFontBackground, "draw-text", QStyle::SP_CustomBase);
    setActionIcon(ui->actionEditorBackground, "preferences-desktop-color", QStyle::SP_CustomBase);
    setActionIcon(ui->actionWordWrap, "format-justify-fill", QStyle::SP_CustomBase);
    setActionIcon(ui->actionShowLineNumber, "format-list-numbered", QStyle::SP_CustomBase);
    // 查看
    setActionIcon(ui->actionToolBar, "view-fullscreen", QStyle::SP_CustomBase);
    setActionIcon(ui->actionStatusBar, "view-statusbar", QStyle::SP_CustomBase);
}

void MainWindow::setupStatusBar()
{
    m_labelLength = new QLabel("length: 0", this);
    m_labelLines = new QLabel("lines: 1", this);
    m_labelPosition = new QLabel("Ln: 1  Col: 1", this);
    m_labelEncoding = new QLabel("UTF-8", this);

    statusBar()->addWidget(m_labelLength);
    statusBar()->addWidget(m_labelLines);
    statusBar()->addWidget(m_labelPosition);
    statusBar()->addPermanentWidget(m_labelEncoding);
}

void MainWindow::setupFindReplaceDialogs()
{
    // 查找/替换对话框在第一次点击菜单时创建，避免启动时占用资源
}

void MainWindow::setMessageDialogsEnabled(bool enabled)
{
    m_messageDialogsEnabled = enabled;
}

void MainWindow::showInfo(const QString &title, const QString &text)
{
    m_lastMessage = title + ": " + text;
    if (m_messageDialogsEnabled) {
        QMessageBox::information(this, title, text);
    } else {
        statusBar()->showMessage(text, 5000);
    }
}

void MainWindow::showWarning(const QString &title, const QString &text)
{
    m_lastMessage = title + ": " + text;
    if (m_messageDialogsEnabled) {
        QMessageBox::warning(this, title, text);
    } else {
        statusBar()->showMessage(text, 5000);
    }
}

// ---------------------------------------------------------------- 文件操作

bool MainWindow::isModified() const
{
    return ui->textEdit->document()->isModified();
}

CodeEditor *MainWindow::editor() const
{
    return ui->textEdit;
}

int MainWindow::autoSaveInterval() const
{
    return m_autoSaveTimer->interval();
}

QString MainWindow::displayFileName() const
{
    if (m_currentFile.isEmpty())
        return QStringLiteral("新建文本文件");
    return QFileInfo(m_currentFile).fileName();
}

void MainWindow::setCurrentFile(const QString &fileName)
{
    m_currentFile = fileName;
    ui->textEdit->document()->setModified(false);
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    setWindowTitle(QString("%1%2 - 编辑器")
                       .arg(isModified() ? "*" : "")
                       .arg(displayFileName()));
}

bool MainWindow::loadFile(const QString &fileName, QString *errorString)
{
    QFile file(fileName);
    if (!file.exists()) {
        if (errorString)
            *errorString = QString("文件不存在：%1").arg(QDir::toNativeSeparators(fileName));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    ui->textEdit->setPlainText(in.readAll());
    file.close();

    setCurrentFile(fileName);
    updateStatusBar();
    updateEditActions();
    return true;
}

bool MainWindow::writeFile(const QString &fileName, QString *errorString)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << ui->textEdit->toPlainText();
    out.flush();
    file.close();

    if (file.error() != QFile::NoError) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }
    return true;
}

bool MainWindow::saveToFile(const QString &fileName, QString *errorString)
{
    if (!writeFile(fileName, errorString))
        return false;

    setCurrentFile(fileName);
    statusBar()->showMessage(QString("已保存到 %1").arg(QDir::toNativeSeparators(fileName)), 3000);
    return true;
}

bool MainWindow::maybeSave()
{
    if (!isModified())
        return true;

    if (!m_messageDialogsEnabled)
        return true;    // 测试模式：按“保存”处理，由调用方决定

    QMessageBox box(this);
    box.setWindowTitle("文本编辑器");
    box.setIcon(QMessageBox::Warning);
    box.setText(QString("文档“%1”已被修改，是否保存？").arg(displayFileName()));
    box.setInformativeText("如果不保存，修改将会丢失。");
    QPushButton *saveBtn = box.addButton("保存(&S)", QMessageBox::AcceptRole);
    QPushButton *discardBtn = box.addButton("不保存(&N)", QMessageBox::DestructiveRole);
    QPushButton *cancelBtn = box.addButton("取消", QMessageBox::RejectRole);
    box.setDefaultButton(saveBtn);
    box.exec();

    if (box.clickedButton() == static_cast<QAbstractButton *>(saveBtn))
        return saveFile();
    if (box.clickedButton() == static_cast<QAbstractButton *>(discardBtn))
        return true;
    Q_UNUSED(cancelBtn)
    return false;
}

bool MainWindow::saveFile()
{
    if (m_currentFile.isEmpty())
        return saveFileAs();

    QString error;
    if (!saveToFile(m_currentFile, &error)) {
        showWarning("保存失败", error);
        return false;
    }
    return true;
}

bool MainWindow::saveFileAs()
{
    QString path = QFileDialog::getSaveFileName(this, "另存为", m_currentFile,
                                                "文本文件 (*.txt);;所有文件 (*.*)");
    if (path.isEmpty())
        return false;

    QString error;
    if (!saveToFile(path, &error)) {
        showWarning("保存失败", error);
        return false;
    }
    return true;
}

bool MainWindow::openFile()
{
    if (!maybeSave())
        return false;

    QString path = QFileDialog::getOpenFileName(this, "打开文件", "",
                                                "文本文件 (*.txt);;所有文件 (*.*)");
    if (path.isEmpty())
        return false;

    QString error;
    if (!loadFile(path, &error)) {
        showWarning("打开失败", error);
        return false;
    }
    return true;
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    ui->textEdit->clear();
    setCurrentFile(QString());
    updateStatusBar();
    updateEditActions();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}

// ---------------------------------------------------------------- Action 槽

void MainWindow::on_actionNew_triggered() { newFile(); }
void MainWindow::on_actionOpen_triggered() { openFile(); }
void MainWindow::on_actionSave_triggered() { saveFile(); }
void MainWindow::on_actionSaveAs_triggered() { saveFileAs(); }
void MainWindow::on_actionExit_triggered() { close(); }

void MainWindow::on_actionUndo_triggered() { ui->textEdit->undo(); }
void MainWindow::on_actionRedo_triggered() { ui->textEdit->redo(); }
void MainWindow::on_actionCut_triggered() { ui->textEdit->cut(); }
void MainWindow::on_actionCopy_triggered() { ui->textEdit->copy(); }
void MainWindow::on_actionPaste_triggered() { ui->textEdit->paste(); }
void MainWindow::on_actionSelectAll_triggered() { ui->textEdit->selectAll(); }

void MainWindow::on_actionFind_triggered()
{
    if (m_findDialog) {
        m_findDialog->show();
        m_findDialog->raise();
        m_findDialog->activateWindow();
        return;
    }

    FindDialog *dialog = new FindDialog(this);
    connect(dialog, &FindDialog::findRequested, this,
            [this](const QString &text, bool caseSensitive, bool searchUp) {
                doFindNext(text, caseSensitive, searchUp);
            });
    dialog->show();
    m_findDialog = dialog;
}

void MainWindow::on_actionReplace_triggered()
{
    if (m_replaceDialog) {
        m_replaceDialog->show();
        m_replaceDialog->raise();
        m_replaceDialog->activateWindow();
        return;
    }

    ReplaceDialog *dialog = new ReplaceDialog(this);
    connect(dialog, &ReplaceDialog::findRequested, this,
            [this](const QString &text, bool caseSensitive, bool searchUp) {
                doFindNext(text, caseSensitive, searchUp);
            });
    connect(dialog, &ReplaceDialog::replaceRequested, this,
            [this](const QString &text, const QString &replacement,
                   bool caseSensitive, bool searchUp) {
                replaceCurrent(text, replacement, caseSensitive, searchUp);
            });
    connect(dialog, &ReplaceDialog::replaceAllRequested, this,
            [this](const QString &text, const QString &replacement,
                   bool caseSensitive, bool searchUp) {
                replaceAll(text, replacement, caseSensitive, searchUp);
            });
    dialog->show();
    m_replaceDialog = dialog;
}

void MainWindow::on_actionFont_triggered()
{
    bool ok = false;
    QFont font = QFontDialog::getFont(&ok, ui->textEdit->font(), this, "选择字体");
    if (!ok)
        return;

    QTextCursor cursor = ui->textEdit->textCursor();
    QTextCharFormat fmt;
    fmt.setFont(font);

    if (cursor.hasSelection()) {
        cursor.mergeCharFormat(fmt);
        ui->textEdit->mergeCurrentCharFormat(fmt);
    } else {
        // 无选中内容时对整个文档生效
        QTextCursor all = ui->textEdit->textCursor();
        all.select(QTextCursor::Document);
        all.mergeCharFormat(fmt);
        ui->textEdit->setCurrentCharFormat(fmt);
        ui->textEdit->setTextCursor(cursor);
    }
}

void MainWindow::on_actionFontColor_triggered()
{
    QColor color = QColorDialog::getColor(Qt::black, this, "选择字体颜色");
    if (!color.isValid())
        return;

    QTextCharFormat fmt;
    fmt.setForeground(color);

    QTextCursor cursor = ui->textEdit->textCursor();
    if (cursor.hasSelection()) {
        cursor.mergeCharFormat(fmt);
        ui->textEdit->mergeCurrentCharFormat(fmt);
    } else {
        ui->textEdit->setCurrentCharFormat(fmt);
    }
}

void MainWindow::on_actionFontBackground_triggered()
{
    QColor color = QColorDialog::getColor(Qt::yellow, this, "选择字体背景色");
    if (!color.isValid())
        return;

    QTextCharFormat fmt;
    fmt.setBackground(color);

    QTextCursor cursor = ui->textEdit->textCursor();
    if (cursor.hasSelection()) {
        cursor.mergeCharFormat(fmt);
        ui->textEdit->mergeCurrentCharFormat(fmt);
    } else {
        ui->textEdit->setCurrentCharFormat(fmt);
    }
}

void MainWindow::on_actionEditorBackground_triggered()
{
    QColor color = QColorDialog::getColor(ui->textEdit->palette().color(QPalette::Base),
                                          this, "选择编辑器背景色");
    if (color.isValid())
        ui->textEdit->setEditorBackground(color);
}

void MainWindow::on_actionWordWrap_triggered(bool checked)
{
    ui->textEdit->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth
                                          : QPlainTextEdit::NoWrap);
}

void MainWindow::on_actionShowLineNumber_triggered(bool checked)
{
    ui->textEdit->setLineNumbersVisible(checked);
}

void MainWindow::on_actionToolBar_triggered(bool checked)
{
    const QList<QToolBar *> toolbars = findChildren<QToolBar *>();
    for (QToolBar *tb : toolbars)
        tb->setVisible(checked);
}

void MainWindow::on_actionStatusBar_triggered(bool checked)
{
    statusBar()->setVisible(checked);
}

void MainWindow::on_actionAutoSave_triggered(bool checked)
{
    if (checked) {
        m_autoSaveTimer->start();
        statusBar()->showMessage(QString("已开启自动保存（每 %1 秒）")
                                     .arg(m_autoSaveTimer->interval() / 1000), 3000);
    } else {
        m_autoSaveTimer->stop();
        statusBar()->showMessage("已关闭自动保存", 3000);
    }
}

void MainWindow::setAutoSaveInterval(int msec)
{
    if (msec > 0)
        m_autoSaveTimer->setInterval(msec);
}

void MainWindow::onAutoSaveTimeout()
{
    if (!isModified())
        return;

    if (m_currentFile.isEmpty()) {
        statusBar()->showMessage("自动保存：文件尚未命名，已跳过", 3000);
        return;
    }

    QString error;
    if (saveToFile(m_currentFile, &error))
        statusBar()->showMessage(QString("已自动保存：%1").arg(displayFileName()), 3000);
    else
        statusBar()->showMessage(QString("自动保存失败：%1").arg(error), 3000);
}

void MainWindow::on_actionAbout_triggered()
{
    QMessageBox::about(this, "关于",
                       "<h2>文本编辑器</h2>"
                       "<p>开发者：樊丰源</p>"
                       "<p>学号：2024414290209</p>"
                       "<p>email: 2940731394@qq.com</p>");
}

// ---------------------------------------------------------------- 状态更新

void MainWindow::updateStatusBar()
{
    QTextCursor cursor = ui->textEdit->textCursor();
    const int line = cursor.blockNumber() + 1;
    const int column = cursor.columnNumber() + 1;
    const int length = ui->textEdit->toPlainText().length();

    m_labelLength->setText(QString("length: %1").arg(length));
    m_labelLines->setText(QString("lines: %1").arg(ui->textEdit->blockCount()));
    m_labelPosition->setText(QString("Ln: %1  Col: %2").arg(line).arg(column));
}

void MainWindow::updateEditActions()
{
    const bool hasSelection = ui->textEdit->textCursor().hasSelection();
    ui->actionCut->setEnabled(hasSelection);
    ui->actionCopy->setEnabled(hasSelection);
    ui->actionPaste->setEnabled(!QApplication::clipboard()->text().isEmpty());
    ui->actionUndo->setEnabled(ui->textEdit->document()->isUndoAvailable());
    ui->actionRedo->setEnabled(ui->textEdit->document()->isRedoAvailable());
}

// ---------------------------------------------------------------- 查找替换

bool MainWindow::doFindNext(const QString &text, bool caseSensitive, bool searchUp)
{
    if (text.isEmpty()) {
        showInfo("查找", "查找内容不能为空。");
        return false;
    }

    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (searchUp)
        flags |= QTextDocument::FindBackward;

    const QTextCursor oldCursor = ui->textEdit->textCursor();

    bool found = ui->textEdit->find(text, flags);
    if (!found) {
        // 循环查找：到文档首/尾后从头再找一次
        QTextCursor cursor = ui->textEdit->textCursor();
        cursor.movePosition(searchUp ? QTextCursor::End : QTextCursor::Start);
        ui->textEdit->setTextCursor(cursor);
        found = ui->textEdit->find(text, flags);
    }

    if (!found) {
        ui->textEdit->setTextCursor(oldCursor);
        showInfo("查找", QString("未找到匹配项“%1”。").arg(text));
    }
    return found;
}

bool MainWindow::replaceCurrent(const QString &text, const QString &replacement,
                                bool caseSensitive, bool searchUp)
{
    if (text.isEmpty()) {
        showInfo("替换", "查找内容不能为空。");
        return false;
    }

    QTextCursor cursor = ui->textEdit->textCursor();
    const QString selected = cursor.selectedText();
    const bool matched = cursor.hasSelection()
            && (caseSensitive ? selected == text : selected.compare(text, Qt::CaseInsensitive) == 0);

    if (!matched && !doFindNext(text, caseSensitive, searchUp))
        return false;

    ui->textEdit->insertPlainText(replacement);
    doFindNext(text, caseSensitive, searchUp);
    return true;
}

int MainWindow::replaceAll(const QString &text, const QString &replacement,
                           bool caseSensitive, bool searchUp)
{
    if (text.isEmpty()) {
        showInfo("替换", "查找内容不能为空。");
        return 0;
    }

    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (searchUp)
        flags |= QTextDocument::FindBackward;

    QTextCursor start = ui->textEdit->textCursor();
    start.movePosition(searchUp ? QTextCursor::End : QTextCursor::Start);
    ui->textEdit->setTextCursor(start);

    // 整个替换过程合并为一次撤销操作
    QTextCursor editBlock(ui->textEdit->document());
    editBlock.beginEditBlock();

    int count = 0;
    while (ui->textEdit->find(text, flags)) {
        ui->textEdit->insertPlainText(replacement);
        ++count;
        if (count > 10000) {
            showWarning("替换", "替换次数超过 10000 次，已强制停止。");
            break;
        }
    }

    editBlock.endEditBlock();
    showInfo("替换", QString("共替换了 %1 处。").arg(count));
    return count;
}
//（注：内容由AI生成）
