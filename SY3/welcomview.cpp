#include "welcomview.h"
#include "ui_welcomview.h"

WelcomView::WelcomView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WelcomView)
{
    ui->setupUi(this);

    connect(ui->btPatient, &QPushButton::clicked, this, &WelcomView::openPatient);
    connect(ui->btDoctor, &QPushButton::clicked, this, &WelcomView::openDoctor);
    connect(ui->btDepartment, &QPushButton::clicked, this, &WelcomView::openDepartment);
}

WelcomView::~WelcomView()
{
    delete ui;
}
