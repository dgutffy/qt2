#include "finddialog.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QRadioButton>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("查找");
    setAttribute(Qt::WA_DeleteOnClose);

    m_findEdit = new QLineEdit(this);
    m_findEdit->setMinimumWidth(220);

    QPushButton *btnFindNext = new QPushButton("查找下一个(F)", this);
    btnFindNext->setDefault(true);

    m_caseCheck = new QCheckBox("区分大小写", this);

    m_radioUp = new QRadioButton("向上(U)", this);
    m_radioDown = new QRadioButton("向下(D)", this);
    m_radioDown->setChecked(true);

    QGroupBox *directionBox = new QGroupBox("方向", this);
    QHBoxLayout *directionLayout = new QHBoxLayout(directionBox);
    directionLayout->addWidget(m_radioUp);
    directionLayout->addWidget(m_radioDown);

    QPushButton *btnCancel = new QPushButton("取消", this);

    QGridLayout *layout = new QGridLayout(this);
    layout->addWidget(new QLabel("查找目标:", this), 0, 0);
    layout->addWidget(m_findEdit, 0, 1);
    layout->addWidget(btnFindNext, 0, 2);
    layout->addWidget(m_caseCheck, 1, 0);
    layout->addWidget(directionBox, 1, 1, 2, 1);
    layout->addWidget(btnCancel, 2, 2);

    connect(btnFindNext, &QPushButton::clicked, this, &FindDialog::onFindClicked);
    connect(btnCancel, &QPushButton::clicked, this, &FindDialog::close);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &FindDialog::onFindClicked);
}

void FindDialog::onFindClicked()
{
    emit findRequested(m_findEdit->text(), m_caseCheck->isChecked(), m_radioUp->isChecked());
}
