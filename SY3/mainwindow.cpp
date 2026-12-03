#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QStatusBar>

#include "loginview.h"
#include "patientview.h"
#include "simpletablepage.h"
#include "welcomview.h"

int MainWindow::s_userId = 0;

namespace {

// 依次在几个可能的位置查找数据库文件，保证换构建目录也能找到
QStringList databaseCandidates()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList list;
    list << QDir(appDir).filePath("sy3.db")
         << QDir(appDir).filePath("../sy3.db")
         << QDir(QDir::currentPath()).filePath("sy3.db")
         << QDir(appDir).filePath("../../SY3/sy3.db")
         << QDir(appDir).filePath("../../../qt/SY3/sy3.db");
    return list;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_login(nullptr)
    , m_welcome(nullptr)
    , m_patient(nullptr)
    , m_doctor(nullptr)
    , m_department(nullptr)
    , m_prevIndex(0)
{
    ui->setupUi(this);

    m_login = new LoginView(this);
    m_welcome = new WelcomView(this);
    m_patient = new PatientView(this);
    m_doctor = new SimpleTablePage("Doctor",
                                   QStringList() << "ID" << "工号" << "姓名" << "科室ID",
                                   this);
    m_department = new SimpleTablePage("Department",
                                       QStringList() << "ID" << "科室名称",
                                       this);

    // 页面顺序必须与 Page 枚举一致
    ui->stackedWidget->addWidget(m_login);
    ui->stackedWidget->addWidget(m_welcome);
    ui->stackedWidget->addWidget(m_patient);
    ui->stackedWidget->addWidget(m_doctor);
    ui->stackedWidget->addWidget(m_department);

    connect(m_login, &LoginView::loginSuccess, this, &MainWindow::onLoginSuccess);
    connect(m_welcome, &WelcomView::openPatient, this, &MainWindow::onOpenPatient);
    connect(m_welcome, &WelcomView::openDoctor, this, &MainWindow::onOpenDoctor);
    connect(m_welcome, &WelcomView::openDepartment, this, &MainWindow::onOpenDepartment);
    connect(ui->btBack, &QPushButton::clicked, this, &MainWindow::onBack);
    connect(ui->btLogout, &QPushButton::clicked, this, &MainWindow::onLogout);

    statusBar()->showMessage("就绪");

    statusBar()->addPermanentWidget(new QLabel("学号 2024414290209  姓名：樊丰源", this));

    goToPage(PageLogin);
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::openDatabase()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");

    QString found;
    const QStringList candidates = databaseCandidates();
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            found = path;
            break;
        }
    }

    if (found.isEmpty()) {
        QMessageBox::critical(nullptr, "数据库错误",
                              "未找到数据库文件 sy3.db。\n请把 sy3.db 复制到程序所在目录：\n"
                                  + QCoreApplication::applicationDirPath());
        return false;
    }

    db.setDatabaseName(found);
    if (!db.open()) {
        QMessageBox::critical(nullptr, "数据库错误",
                              "无法打开数据库：\n" + found + "\n原因：" + db.lastError().text());
        return false;
    }

    QSqlQuery pragma;
    pragma.exec("PRAGMA foreign_keys = ON");
    qInfo() << "database opened:" << found;
    return true;
}

void MainWindow::logEvent(const QString &event)
{
    QSqlQuery maxQuery;
    maxQuery.exec("SELECT IFNULL(MAX(CAST(ID AS INTEGER)), 0) + 1 FROM History");
    const int nextId = maxQuery.next() ? maxQuery.value(0).toInt() : 1;

    QSqlQuery query;
    query.prepare("INSERT INTO History(ID, USER_ID, EVENT, TIMESTAMP) "
                  "VALUES(?, ?, ?, datetime('now', 'localtime'))");
    query.addBindValue(QString::number(nextId));
    query.addBindValue(QString::number(s_userId));
    query.addBindValue(event);
    if (!query.exec())
        qWarning() << "write History failed:" << query.lastError().text();
}

int MainWindow::currentUserId()
{
    return s_userId;
}

void MainWindow::goToPage(Page page)
{
    const int current = ui->stackedWidget->currentIndex();
    if (current != static_cast<int>(page))
        m_prevIndex = current;

    ui->stackedWidget->setCurrentIndex(static_cast<int>(page));
    setTitle(titleFor(static_cast<int>(page)));

    switch (page) {
    case PagePatient:
        m_patient->refresh();
        break;
    case PageDoctor:
        m_doctor->refresh();
        break;
    case PageDepartment:
        m_department->refresh();
        break;
    default:
        break;
    }
}

QString MainWindow::titleFor(int index) const
{
    switch (index) {
    case PageLogin:
        return "登录";
    case PageWelcome:
        return "欢迎";
    case PagePatient:
        return "患者管理";
    case PageDoctor:
        return "医生管理";
    case PageDepartment:
        return "科室管理";
    default:
        return QString();
    }
}

void MainWindow::setTitle(const QString &text)
{
    ui->labelTitle->setText(text);
}

void MainWindow::onLoginSuccess(const QString &fullname, int userId)
{
    s_userId = userId;
    logEvent("用户 " + fullname + " 登录系统");

    goToPage(PageWelcome);
    setTitle("欢迎，" + fullname);
    statusBar()->showMessage("当前用户：" + fullname + "（ID " + QString::number(userId) + "）");
}

void MainWindow::onLogout()
{
    if (ui->stackedWidget->currentIndex() == PageLogin)
        return;

    if (QMessageBox::question(this, "注销", "确定退出当前账号吗？")
        != QMessageBox::Yes)
        return;

    logEvent("用户注销");
    s_userId = 0;

    goToPage(PageLogin);
    statusBar()->showMessage("已注销");
}

void MainWindow::onBack()
{
    const int current = ui->stackedWidget->currentIndex();
    if (current == PageLogin)
        return;

    int target = m_prevIndex;
    if (target == current || target < 0)
        target = PageWelcome;

    m_prevIndex = current;
    ui->stackedWidget->setCurrentIndex(target);
    setTitle(titleFor(target));
}

void MainWindow::onOpenPatient()
{
    goToPage(PagePatient);
}

void MainWindow::onOpenDoctor()
{
    goToPage(PageDoctor);
}

void MainWindow::onOpenDepartment()
{
    goToPage(PageDepartment);
}
