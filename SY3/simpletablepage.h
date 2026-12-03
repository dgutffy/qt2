#ifndef SIMPLETABLEPAGE_H
#define SIMPLETABLEPAGE_H

#include <QWidget>

class QLabel;
class QSqlTableModel;
class QTableView;

// 选做模块的通用只读列表页（科室管理 / 医生管理），后续可参照 PatientView 扩展增删改
class SimpleTablePage : public QWidget
{
    Q_OBJECT

public:
    SimpleTablePage(const QString &table, const QStringList &headers,
                    QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    QSqlTableModel *m_model;
    QTableView *m_view;
    QLabel *m_label;
};

#endif // SIMPLETABLEPAGE_H
