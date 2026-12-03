#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class LoginView;
class WelcomView;
class PatientView;
class SimpleTablePage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // 页面索引，与 stackedWidget 中添加页面的顺序一致
    enum Page {
        PageLogin = 0,
        PageWelcome = 1,
        PagePatient = 2,
        PageDoctor = 3,
        PageDepartment = 4
    };

    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 打开数据库：找不到文件、打开失败都会给出明确提示并返回 false
    static bool openDatabase();
    // 记录一条用户操作到 History 表（选做功能，失败也不影响主流程）
    static void logEvent(const QString &event);
    static int currentUserId();

    void goToPage(Page page);

private slots:
    void onLoginSuccess(const QString &fullname, int userId);
    void onLogout();
    void onBack();
    void onOpenPatient();
    void onOpenDoctor();
    void onOpenDepartment();

private:
    QString titleFor(int index) const;
    void setTitle(const QString &text);

    Ui::MainWindow *ui;
    LoginView *m_login;
    WelcomView *m_welcome;
    PatientView *m_patient;
    SimpleTablePage *m_doctor;
    SimpleTablePage *m_department;

    int m_prevIndex;

    static int s_userId;
};

#endif // MAINWINDOW_H
