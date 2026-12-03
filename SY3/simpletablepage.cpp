#include "simpletablepage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

SimpleTablePage::SimpleTablePage(const QString &table, const QStringList &headers,
                                 QWidget *parent)
    : QWidget(parent)
    , m_model(nullptr)
    , m_view(new QTableView(this))
    , m_label(new QLabel(this))
{
    m_model = new QSqlTableModel(this, QSqlDatabase::database());
    m_model->setTable(table);
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setAlternatingRowColors(true);
    m_view->horizontalHeader()->setStretchLastSection(true);

    QPushButton *refreshButton = new QPushButton("刷新", this);
    QLabel *hint = new QLabel("选做模块：当前提供列表查看，可按“患者管理”的方式继续扩展增删改。", this);

    QHBoxLayout *topLayout = new QHBoxLayout;
    topLayout->addWidget(refreshButton);
    topLayout->addWidget(hint);
    topLayout->addStretch();

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_view);
    mainLayout->addWidget(m_label);

    connect(refreshButton, &QPushButton::clicked, this, &SimpleTablePage::refresh);

    refresh();
}

void SimpleTablePage::refresh()
{
    m_model->select();

    if (m_model->rowCount() == 0)
        m_label->setText(QString("表 %1 暂无数据").arg(m_model->tableName()));
    else
        m_label->setText(QString("共 %1 条记录").arg(m_model->rowCount()));
}
