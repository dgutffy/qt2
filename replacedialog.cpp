#include "replacedialog.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("替换");
    setAttribute(Qt::WA_DeleteOnClose);

    m_findEdit = new QLineEdit(this);
    m_findEdit->setMinimumWidth(220);
    m_replaceEdit = new QLineEdit(this);

    QPushButton *btnFindNext = new QPushButton("查找下一个(F)", this);
    btnFindNext->setDefault(true);
    QPushButton *btnReplace = new QPushButton("替换(R)", this);
    QPushButton *btnReplaceAll = new QPushButton("全部替换(A)", this);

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
    layout->addWidget(new QLabel("替换为:", this), 1, 0);
    layout->addWidget(m_replaceEdit, 1, 1);
    layout->addWidget(btnReplace, 1, 2);
    layout->addWidget(m_caseCheck, 2, 0);
    layout->addWidget(directionBox, 2, 1);
    layout->addWidget(btnReplaceAll, 2, 2);
    layout->addWidget(btnCancel, 3, 2);

    connect(btnFindNext, &QPushButton::clicked, this, &ReplaceDialog::onFindClicked);
    connect(btnReplace, &QPushButton::clicked, this, &ReplaceDialog::onReplaceClicked);
    connect(btnReplaceAll, &QPushButton::clicked, this, &ReplaceDialog::onReplaceAllClicked);
    connect(btnCancel, &QPushButton::clicked, this, &ReplaceDialog::close);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &ReplaceDialog::onFindClicked);
}

bool ReplaceDialog::caseSensitive() const
{
    return m_caseCheck->isChecked();
}

bool ReplaceDialog::searchUp() const
{
    return m_radioUp->isChecked();
}

void ReplaceDialog::onFindClicked()
{
    emit findRequested(m_findEdit->text(), caseSensitive(), searchUp());
}

void ReplaceDialog::onReplaceClicked()
{
    emit replaceRequested(m_findEdit->text(), m_replaceEdit->text(),
                          caseSensitive(), searchUp());
}

void ReplaceDialog::onReplaceAllClicked()
{
    emit replaceAllRequested(m_findEdit->text(), m_replaceEdit->text(),
                             caseSensitive(), searchUp());
}
