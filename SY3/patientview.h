#ifndef PATIENTVIEW_H
#define PATIENTVIEW_H

#include <QWidget>

namespace Ui {
class PatientView;
}

class QSqlTableModel;

class PatientView : public QWidget
{
    Q_OBJECT

public:
    explicit PatientView(QWidget *parent = nullptr);
    ~PatientView();

public slots:
    // 重新查询数据库并刷新表格，供主窗口切页时调用
    void refresh();

private slots:
    void onSearch();
    void onClearFilter();
    void onAdd();
    void onEdit();
    void onDelete();
    void onSaveInline();

private:
    void updateCount();
    QString currentPatientId() const;

    Ui::PatientView *ui;
    QSqlTableModel *m_model;
};

#endif // PATIENTVIEW_H
