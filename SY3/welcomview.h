#ifndef WELCOMVIEW_H
#define WELCOMVIEW_H

#include <QWidget>

namespace Ui {
class WelcomView;
}

class WelcomView : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomView(QWidget *parent = nullptr);
    ~WelcomView();

signals:
    // 三个模块入口，主窗口收到后切换到对应页面
    void openPatient();
    void openDoctor();
    void openDepartment();

private:
    Ui::WelcomView *ui;
};

#endif // WELCOMVIEW_H
