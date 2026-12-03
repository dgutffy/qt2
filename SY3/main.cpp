#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("诊疗系统");

    // 数据库必须在主窗口之前打开；失败时 openDatabase() 内部已弹出明确提示
    if (!MainWindow::openDatabase())
        return 1;

    MainWindow w;
    w.show();
    return a.exec();
}
