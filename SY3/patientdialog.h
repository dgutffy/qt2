#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>

namespace Ui {
class PatientDialog;
}

class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    // 新增模式
    explicit PatientDialog(QWidget *parent = nullptr);
    // 修改模式：按主键读取已有记录
    PatientDialog(const QString &patientId, QWidget *parent);

    ~PatientDialog();

private slots:
    void onSave();

private:
    void loadPatient(const QString &patientId);
    bool idCardExists(const QString &idCard) const;

    Ui::PatientDialog *ui;
    QString m_id; // 为空表示新增
};

#endif // PATIENTDIALOG_H
