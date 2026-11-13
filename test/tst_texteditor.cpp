#include <QtTest/QtTest>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QStatusBar>
#include <QLabel>
#include <QTextStream>

#include "../mainwindow.h"
#include "../codeeditor.h"

class TestTextEditor : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *m_dir = nullptr;

    QString writeTempFile(const QString &name, const QString &content)
    {
        const QString path = m_dir->filePath(name);
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
            return QString();
        QTextStream out(&f);
        out.setCodec("UTF-8");
        out << content;
        f.close();
        return path;
    }

    QString readFile(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return QString();
        QTextStream in(&f);
        in.setCodec("UTF-8");
        return in.readAll();
    }

private slots:
    void initTestCase()
    {
        m_dir = new QTemporaryDir;
        QVERIFY(m_dir->isValid());
    }

    void cleanupTestCase()
    {
        delete m_dir;
    }

    // 1. 启动状态：标题、状态栏、Action 初始使能
    void initialUiState()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QCOMPARE(w.windowTitle(), QString("新建文本文件 - 编辑器"));
        QCOMPARE(w.editor()->toPlainText(), QString());
        QCOMPARE(w.editor()->lineNumberAreaWidth() > 0, true);

        QAction *cut = w.findChild<QAction *>("actionCut");
        QAction *copy = w.findChild<QAction *>("actionCopy");
        QAction *undo = w.findChild<QAction *>("actionUndo");
        QAction *redo = w.findChild<QAction *>("actionRedo");
        QVERIFY(cut && copy && undo && redo);
        QCOMPARE(cut->isEnabled(), false);
        QCOMPARE(copy->isEnabled(), false);
        QCOMPARE(undo->isEnabled(), false);
        QCOMPARE(redo->isEnabled(), false);
    }

    // 2. 打开 + 修改标记 + 保存 的完整流程
    void openModifySave()
    {
        const QString path = writeTempFile("sample.txt", "第一行\n第二行\n");
        QVERIFY(!path.isEmpty());

        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QVERIFY(w.loadFile(path));
        QCOMPARE(w.windowTitle(), QString("sample.txt - 编辑器"));
        QCOMPARE(w.editor()->toPlainText(), QString("第一行\n第二行\n"));
        QCOMPARE(w.isModified(), false);

        w.editor()->moveCursor(QTextCursor::End);
        w.editor()->insertPlainText("新增内容");
        QCOMPARE(w.isModified(), true);
        QCOMPARE(w.windowTitle(), QString("*sample.txt - 编辑器"));

        QVERIFY(w.saveToFile(path));
        QCOMPARE(w.isModified(), false);
        QCOMPARE(w.windowTitle(), QString("sample.txt - 编辑器"));
        QCOMPARE(readFile(path), QString("第一行\n第二行\n新增内容"));
    }

    // 3. 边界：打开不存在的文件
    void openMissingFile()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.loadFile(m_dir->filePath("不存在.txt"));
        QString error;
        QCOMPARE(w.loadFile(m_dir->filePath("不存在.txt"), &error), false);
        QVERIFY(error.contains("文件不存在"));
        QCOMPARE(w.editor()->toPlainText(), QString());
    }

    // 4. 边界：保存到无写权限的目录
    void saveToReadOnlyDirectory()
    {
        QTemporaryDir roDir;
        QVERIFY(roDir.isValid());
        const QString sub = roDir.filePath("readonly");
        QVERIFY(QDir().mkpath(sub));
        QFile::setPermissions(sub, QFile::ReadOwner | QFile::ExeOwner);

        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->insertPlainText("只读目录测试");

        QString error;
        const bool ok = w.saveToFile(sub + "/out.txt", &error);
        QCOMPARE(ok, false);
        QVERIFY(!error.isEmpty());
        QCOMPARE(w.isModified(), true);   // 保存失败后仍保持“已修改”

        QFile::setPermissions(sub, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    // 5. 撤销 / 重做 的使能状态与结果
    void undoRedo()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QAction *undo = w.findChild<QAction *>("actionUndo");
        QAction *redo = w.findChild<QAction *>("actionRedo");

        w.editor()->insertPlainText("abc");
        QCOMPARE(undo->isEnabled(), true);
        QCOMPARE(redo->isEnabled(), false);

        undo->trigger();
        QCOMPARE(w.editor()->toPlainText(), QString());
        QCOMPARE(redo->isEnabled(), true);

        redo->trigger();
        QCOMPARE(w.editor()->toPlainText(), QString("abc"));
    }

    // 6. 剪切 / 复制 / 粘贴：使能状态与内容
    void cutCopyPaste()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QAction *cut = w.findChild<QAction *>("actionCut");
        QAction *copy = w.findChild<QAction *>("actionCopy");
        QAction *paste = w.findChild<QAction *>("actionPaste");

        QApplication::clipboard()->clear();
        w.editor()->setPlainText("hello world");
        QCOMPARE(paste->isEnabled(), false);

        QTextCursor c = w.editor()->textCursor();
        c.setPosition(0);
        c.setPosition(5, QTextCursor::KeepAnchor);
        w.editor()->setTextCursor(c);
        QCOMPARE(cut->isEnabled(), true);
        QCOMPARE(copy->isEnabled(), true);

        copy->trigger();
        QCOMPARE(QApplication::clipboard()->text(), QString("hello"));
        QCOMPARE(paste->isEnabled(), true);

        cut->trigger();
        QCOMPARE(w.editor()->toPlainText(), QString(" world"));

        w.editor()->moveCursor(QTextCursor::Start);
        paste->trigger();
        QCOMPARE(w.editor()->toPlainText(), QString("hello world"));
    }

    // 7. 边界：查找不存在的字符串
    void findNotFound()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("hello world");

        QString before = w.editor()->toPlainText();
        QCOMPARE(w.doFindNext("xyz", false, false), false);
        QVERIFY(w.lastMessage().contains("未找到"));
        QCOMPARE(w.editor()->toPlainText(), before);
    }

    // 8. 查找的循环回绕
    void findWrapAround()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("abc def abc");

        w.editor()->moveCursor(QTextCursor::End);
        QCOMPARE(w.doFindNext("abc", false, false), true);   // 回绕到第 1 个
        QCOMPARE(w.editor()->textCursor().selectedText(), QString("abc"));
        QCOMPARE(w.doFindNext("abc", false, false), true);   // 第 2 个
        QCOMPARE(w.editor()->textCursor().selectedText(), QString("abc"));
    }

    // 9. 区分大小写
    void findCaseSensitive()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("Apple apple");

        QCOMPARE(w.doFindNext("apple", false, false), true);
        QCOMPARE(w.editor()->textCursor().selectedText(), QString("Apple")); // 不区分大小写时先命中 Apple
        w.clearLastMessage();
        QCOMPARE(w.doFindNext("Apple", true, false), true);
        QCOMPARE(w.editor()->textCursor().selectedText(), QString("Apple"));
    }

    // 10. 全部替换 + 单次撤销
    void replaceAllAndSingleUndo()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        const QString original = "a a a";
        w.editor()->setPlainText(original);

        QCOMPARE(w.replaceAll("a", "b", false, false), 3);
        QCOMPARE(w.editor()->toPlainText(), QString("b b b"));
        QVERIFY(w.lastMessage().contains("3"));

        w.editor()->undo();     // 一次撤销应恢复全部替换
        QCOMPARE(w.editor()->toPlainText(), original);
    }

    // 11. 边界：查找/替换内容为空
    void emptySearchText()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("abc");

        QCOMPARE(w.doFindNext("", false, false), false);
        QVERIFY(w.lastMessage().contains("不能为空"));
        QCOMPARE(w.replaceAll("", "x", false, false), 0);
        QCOMPARE(w.editor()->toPlainText(), QString("abc"));
    }

    // 12. 边界：替换文本包含查找文本（自我嵌套）
    void replaceWithSelfContaining()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("a a a");

        QCOMPARE(w.replaceAll("a", "aa", false, false), 3);
        QCOMPARE(w.editor()->toPlainText(), QString("aa aa aa"));
    }

    // 13. 自动换行 / 行号开关
    void wrapAndLineNumberToggle()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QAction *wrap = w.findChild<QAction *>("actionWordWrap");
        QAction *lineNo = w.findChild<QAction *>("actionShowLineNumber");

        QCOMPARE(w.editor()->lineWrapMode(), QPlainTextEdit::WidgetWidth);
        wrap->trigger();
        QCOMPARE(w.editor()->lineWrapMode(), QPlainTextEdit::NoWrap);

        QVERIFY(w.editor()->lineNumberAreaWidth() > 0);
        lineNo->trigger();
        QCOMPARE(w.editor()->lineNumberAreaWidth(), 0);
        QCOMPARE(w.editor()->lineNumbersVisible(), false);
        lineNo->trigger();
        QVERIFY(w.editor()->lineNumberAreaWidth() > 0);
    }

    // 14. 编辑器背景色
    void editorBackground()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        const QColor dark("#1e1e1e");
        w.editor()->setEditorBackground(dark);
        QCOMPARE(w.editor()->palette().color(QPalette::Base), dark);
    }

    // 15. 状态栏信息随光标/文本更新
    void statusBarInfo()
    {
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        w.editor()->setPlainText("abc\ndef");
        w.editor()->moveCursor(QTextCursor::End);
        QTest::qWait(50);
        QList<QLabel *> labels = w.statusBar()->findChildren<QLabel *>();
        QVERIFY(labels.size() >= 3);
    }

    // 16. 自动保存
    void autoSave()
    {
        const QString path = writeTempFile("auto.txt", "初始内容");
        MainWindow w;
        w.setMessageDialogsEnabled(false);
        w.show();
        QVERIFY(w.loadFile(path));

        w.setAutoSaveInterval(100);
        QAction *autoSave = w.findChild<QAction *>("actionAutoSave");
        autoSave->trigger();             // 触发 on_actionAutoSave_triggered(bool)
        QVERIFY(autoSave->isChecked());

        w.editor()->insertPlainText("+追加");
        QTest::qWait(300);
        QCOMPARE(w.isModified(), false);
        QVERIFY(readFile(path).contains("+追加"));
    }
};

QTEST_MAIN(TestTextEditor)
#include "tst_texteditor.moc"
