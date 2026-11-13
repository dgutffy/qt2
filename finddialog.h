#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>

class QLineEdit;
class QCheckBox;
class QRadioButton;

class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(QWidget *parent = nullptr);

signals:
    void findRequested(const QString &text, bool caseSensitive, bool searchUp);

private slots:
    void onFindClicked();

private:
    QLineEdit *m_findEdit;
    QCheckBox *m_caseCheck;
    QRadioButton *m_radioUp;
    QRadioButton *m_radioDown;
};

#endif // FINDDIALOG_H
