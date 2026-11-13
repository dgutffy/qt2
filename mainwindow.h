#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPointer>

class CodeEditor;
class FindDialog;
class ReplaceDialog;
class QTimer;
class QLabel;
class QCloseEvent;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // ---------- 供测试与外部调用使用的接口 ----------
    bool loadFile(const QString &fileName, QString *errorString = nullptr);
    bool saveToFile(const QString &fileName, QString *errorString = nullptr);
    bool maybeSave();                       // 有未保存修改时提示用户
    QString currentFileName() const { return m_currentFile; }
    bool isModified() const;
    CodeEditor *editor() const;
    int autoSaveInterval() const;

    // 查找 / 替换（返回处理结果，便于自动化测试）
    bool doFindNext(const QString &text, bool caseSensitive, bool searchUp);
    bool replaceCurrent(const QString &text, const QString &replacement,
                        bool caseSensitive, bool searchUp);
    int replaceAll(const QString &text, const QString &replacement,
                   bool caseSensitive, bool searchUp);

    // 测试辅助：关闭模态对话框，把提示信息记录到 lastMessage()
    void setMessageDialogsEnabled(bool enabled);
    QString lastMessage() const { return m_lastMessage; }
    void clearLastMessage() { m_lastMessage.clear(); }

public slots:
    void newFile();
    Q_INVOKABLE bool openFile();
    Q_INVOKABLE bool saveFile();
    Q_INVOKABLE bool saveFileAs();
    void setAutoSaveInterval(int msec);

private slots:
    // 由 ui 文件中的 action 自动连接（connectSlotsByName）
    void on_actionNew_triggered();
    void on_actionOpen_triggered();
    void on_actionSave_triggered();
    void on_actionSaveAs_triggered();
    void on_actionExit_triggered();
    void on_actionUndo_triggered();
    void on_actionRedo_triggered();
    void on_actionCut_triggered();
    void on_actionCopy_triggered();
    void on_actionPaste_triggered();
    void on_actionSelectAll_triggered();
    void on_actionFind_triggered();
    void on_actionReplace_triggered();
    void on_actionFont_triggered();
    void on_actionFontColor_triggered();
    void on_actionFontBackground_triggered();
    void on_actionEditorBackground_triggered();
    void on_actionWordWrap_triggered(bool checked);
    void on_actionShowLineNumber_triggered(bool checked);
    void on_actionToolBar_triggered(bool checked);
    void on_actionStatusBar_triggered(bool checked);
    void on_actionAutoSave_triggered(bool checked);
    void on_actionAbout_triggered();

    void updateWindowTitle();
    void updateStatusBar();
    void updateEditActions();
    void onAutoSaveTimeout();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupActions();
    void setupStatusBar();
    void setupFindReplaceDialogs();
    void setCurrentFile(const QString &fileName);
    QString displayFileName() const;
    bool writeFile(const QString &fileName, QString *errorString);
    void showInfo(const QString &title, const QString &text);
    void showWarning(const QString &title, const QString &text);

    Ui::MainWindow *ui;
    QLabel *m_labelLength = nullptr;
    QLabel *m_labelLines = nullptr;
    QLabel *m_labelPosition = nullptr;
    QLabel *m_labelEncoding = nullptr;
    QString m_currentFile;
    QTimer *m_autoSaveTimer;
    QPointer<FindDialog> m_findDialog;
    QPointer<ReplaceDialog> m_replaceDialog;
    bool m_messageDialogsEnabled = true;
    QString m_lastMessage;
};

#endif // MAINWINDOW_H
//（注：内容由AI生成）
