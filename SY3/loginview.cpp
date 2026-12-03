#include "loginview.h"
#include "ui_loginview.h"

#include <QInputDialog>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginView)
{
    ui->setupUi(this);

    // 设计器里没设密码模式，这里补上，避免明文显示
    ui->inputeUserPassword->setEchoMode(QLineEdit::Password);

    connect(ui->btSignIn, &QPushButton::clicked, this, &LoginView::onLogin);
    connect(ui->btSignUp, &QPushButton::clicked, this, &LoginView::onRegister);
    connect(ui->inputeUserPassword, &QLineEdit::returnPressed, this, &LoginView::onLogin);
}

LoginView::~LoginView()
{
    delete ui;
}

void LoginView::onLogin()
{
    const QString user = ui->inputeUserName->text().trimmed();
    const QString password = ui->inputeUserPassword->text();

    // 1. 必填校验
    if (user.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "登录失败", "用户名和密码不能为空。");
        return;
    }

    // 2. 先判断用户名是否存在，才能区分“用户不存在”和“密码错误”
    QSqlQuery check;
    check.prepare("SELECT COUNT(*) FROM User WHERE USERNAME = ?");
    check.addBindValue(user);
    if (!check.exec()) {
        QMessageBox::critical(this, "数据库错误", check.lastError().text());
        return;
    }
    check.next();
    if (check.value(0).toInt() == 0) {
        QMessageBox::warning(this, "登录失败", "用户名不存在，请检查后重试。");
        return;
    }

    // 3. 参数化查询校验用户名和密码，避免 SQL 注入
    QSqlQuery query;
    query.prepare("SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?");
    query.addBindValue(user);
    query.addBindValue(password);

    if (!query.exec()) {
        QMessageBox::critical(this, "数据库错误", query.lastError().text());
        return;
    }

    if (query.next()) {
        const int id = query.value(0).toInt();
        const QString fullname = query.value(1).toString();
        ui->inputeUserPassword->clear();
        emit loginSuccess(fullname, id);
    } else {
        QMessageBox::warning(this, "登录失败", "密码错误，请重新输入。");
        ui->inputeUserPassword->selectAll();
        ui->inputeUserPassword->setFocus();
    }
}

void LoginView::onRegister()
{
    bool ok = false;
    const QString user = QInputDialog::getText(this, "注册新用户", "用户名：",
                                               QLineEdit::Normal, QString(), &ok)
                             .trimmed();
    if (!ok || user.isEmpty())
        return;

    const QString password = QInputDialog::getText(this, "注册新用户", "密码：",
                                                   QLineEdit::Password, QString(), &ok);
    if (!ok || password.isEmpty())
        return;

    QSqlQuery check;
    check.prepare("SELECT COUNT(*) FROM User WHERE USERNAME = ?");
    check.addBindValue(user);
    if (!check.exec()) {
        QMessageBox::critical(this, "数据库错误", check.lastError().text());
        return;
    }
    check.next();
    if (check.value(0).toInt() > 0) {
        QMessageBox::warning(this, "注册失败", "该用户名已存在。");
        return;
    }

    // User.ID 是文本主键，没有自增，这里取“最大数字 ID + 1”
    QSqlQuery maxQuery;
    maxQuery.exec("SELECT IFNULL(MAX(CAST(ID AS INTEGER)), 0) + 1 FROM User");
    const int nextId = maxQuery.next() ? maxQuery.value(0).toInt() : 1;

    QSqlQuery insert;
    insert.prepare("INSERT INTO User(ID, FULLNAME, USERNAME, PASSWORD) VALUES(?, ?, ?, ?)");
    insert.addBindValue(QString::number(nextId));
    insert.addBindValue(user);
    insert.addBindValue(user);
    insert.addBindValue(password);

    if (!insert.exec()) {
        QMessageBox::critical(this, "注册失败", insert.lastError().text());
        return;
    }

    QMessageBox::information(this, "注册成功", "账号已创建，请使用新账号登录。");
    ui->inputeUserName->setText(user);
    ui->inputeUserPassword->clear();
    ui->inputeUserPassword->setFocus();
}
