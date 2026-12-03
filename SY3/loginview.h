#ifndef LOGINVIEW_H
#define LOGINVIEW_H

#include <QWidget>

namespace Ui {
class LoginView;
}

class LoginView : public QWidget
{
    Q_OBJECT

public:
    explicit LoginView(QWidget *parent = nullptr);
    ~LoginView();

signals:
    // 登录成功后把用户信息抛给主窗口，由主窗口负责切页
    void loginSuccess(const QString &fullname, int userId);

private slots:
    void onLogin();
    void onRegister();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
