#include <QApplication>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QLineEdit>
#include <QTextBlock>
#include <QFont>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>
#include <QAction>
#include <QTextCharFormat>
#include <QTimer>

#include "../mainwindow.h"
#include "../codeeditor.h"
#include "../finddialog.h"
#include "../replacedialog.h"

namespace {

void saveWidget(QWidget *widget, const QString &filePath)
{
    QApplication::processEvents();
    QApplication::processEvents();
    widget->grab().save(filePath);
}

QString makeDemoFile(const QString &dir)
{
    const QString path = dir + "/demo.txt";
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return QString();
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QString::fromUtf8(R"DEMO(Qt 应用程序开发 —— 实验2：简单文本编辑器

1. 菜单与工具栏按功能分组：文件 / 编辑 / 格式 / 查看
2. 用 QAction 同时驱动菜单项和工具按钮
3. 文件读写使用 QFile + QTextStream，编码为 UTF-8
4. 窗口标题随文件修改状态自动添加 * 前缀
5. 左侧显示行号，当前行高亮（QPlainTextEdit 派生类）
6. 状态栏实时显示字符数、行数和光标位置

void MainWindow::updateWindowTitle()
{
    setWindowTitle(QString("%1%2 - 编辑器")
        .arg(isModified() ? "*" : "")
        .arg(displayFileName()));
}
)DEMO");
    file.close();
    return path;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (QIcon::fromTheme("edit-cut").isNull() && QDir("/usr/share/icons").exists()) {
        QStringList paths = QIcon::themeSearchPaths();
        paths << "/usr/share/icons";
        QIcon::setThemeSearchPaths(paths);
        QIcon::setThemeName("Humanity");
    }
    // 不调用 setFont：QPlainTextEdit 的字符格式会与全局字体冲突，导致颜色设置不生效

    const QString outDir = argc > 1 ? QString(argv[1]) : QString("shots");
    QDir().mkpath(outDir);
    const QString demo = makeDemoFile(QDir::tempPath());

    MainWindow window;
    window.resize(1000, 690);
    window.setMessageDialogsEnabled(false);
    window.show();
    window.loadFile(demo);

    // 1. 主界面（行号、状态栏、分组工具栏、菜单）
    saveWidget(&window, outDir + "/01_main_window.png");

    // 2. 格式设置效果：字体颜色 + 字体背景色 + 编辑器背景色
    CodeEditor *editor = window.editor();
    QTextCursor cursor = editor->textCursor();
    cursor.setPosition(0);
    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    editor->setEditorBackground(QColor("#fbfbf7"));
    QTextCharFormat fmt;
    fmt.setForeground(QColor("#c0392b"));
    fmt.setBackground(QColor("#fdf2c8"));
    cursor.mergeCharFormat(fmt);
    editor->setTextCursor(cursor);
    cursor.clearSelection();
    editor->setTextCursor(cursor);
    saveWidget(&window, outDir + "/02_format_demo.png");

    // 3. 关闭前未保存提示
    QMessageBox prompt(&window);
    prompt.setWindowTitle("文本编辑器");
    prompt.setIcon(QMessageBox::Warning);
    prompt.setText("文档“demo.txt”已被修改，是否保存？");
    prompt.setInformativeText("如果不保存，修改将会丢失。");
    prompt.addButton("保存(&S)", QMessageBox::AcceptRole);
    prompt.addButton("不保存(&N)", QMessageBox::DestructiveRole);
    prompt.addButton("取消", QMessageBox::RejectRole);
    prompt.show();
    QApplication::processEvents();
    prompt.grab().save(outDir + "/03_unsaved_prompt.png");
    prompt.close();

    // 4. 查找对话框
    FindDialog findDialog(&window);
    findDialog.findChild<QLineEdit *>()->setText("QAction");
    findDialog.show();
    QApplication::processEvents();
    findDialog.grab().save(outDir + "/04_find_dialog.png");
    findDialog.close();

    // 5. 替换对话框
    ReplaceDialog replaceDialog(&window);
    QList<QLineEdit *> edits = replaceDialog.findChildren<QLineEdit *>();
    if (edits.size() >= 2) {
        edits.at(0)->setText("QPlainTextEdit");
        edits.at(1)->setText("CodeEditor");
    }
    replaceDialog.show();
    QApplication::processEvents();
    replaceDialog.grab().save(outDir + "/05_replace_dialog.png");
    replaceDialog.close();

    // 6. 查找未找到提示
    QMessageBox info(&window);
    info.setWindowTitle("查找");
    info.setIcon(QMessageBox::Information);
    info.setText("未找到匹配项“xyz”。");
    info.show();
    QApplication::processEvents();
    info.grab().save(outDir + "/06_not_found.png");
    info.close();

    // 7. 关于对话框
    QMessageBox about(&window);
    about.setWindowTitle("关于");
    about.setTextFormat(Qt::RichText);
    about.setText("<h2>文本编辑器</h2><p>开发者：樊丰源</p>"
                  "<p>学号：2024414290209</p>"
                  "<p>email: 2940731394@qq.com</p>");
    about.show();
    QApplication::processEvents();
    about.grab().save(outDir + "/07_about.png");
    about.close();

    // 8. 关闭自动换行 + 隐藏行号
    window.findChild<QAction *>("actionWordWrap")->trigger();
    window.findChild<QAction *>("actionShowLineNumber")->trigger();
    saveWidget(&window, outDir + "/08_nowrap_nolinenumber.png");

    QFile::remove(demo);
    return 0;
}
