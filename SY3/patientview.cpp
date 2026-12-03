#include "patientview.h"
#include "ui_patientview.h"

#include <QDebug>
#include <QHeaderView>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlTableModel>

#include "patientdialog.h"
#include "sexdelegate.h"

PatientView::PatientView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientView)
    , m_model(nullptr)
{
    ui->setupUi(this);

    // 用默认连接构造 model，setTable 之后才有列
    m_model = new QSqlTableModel(this, QSqlDatabase::database());
    m_model->setTable("Patient");
    // 手动提交：修改后点“保存修改”才写回数据库，便于观察刷新过程
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    const QStringList headers = QStringList() << "ID" << "身份证" << "姓名" << "性别"
                                              << "出生日期" << "身高(cm)" << "体重(kg)"
                                              << "手机号" << "年龄" << "创建时间";
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    ui->tableView->setModel(m_model);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->setColumnWidth(1, 150);
    // 性别列用自定义代理下拉选择，避免手工输入 0/1
    ui->tableView->setItemDelegateForColumn(3, new SexDelegate(this));

    connect(ui->btSearch, &QPushButton::clicked, this, &PatientView::onSearch);
    connect(ui->editSearch, &QLineEdit::returnPressed, this, &PatientView::onSearch);
    connect(ui->btClear, &QPushButton::clicked, this, &PatientView::onClearFilter);
    connect(ui->btAdd, &QPushButton::clicked, this, &PatientView::onAdd);
    connect(ui->btEdit, &QPushButton::clicked, this, &PatientView::onEdit);
    connect(ui->tableView, &QTableView::doubleClicked, this, &PatientView::onEdit);
    connect(ui->btDelete, &QPushButton::clicked, this, &PatientView::onDelete);
    connect(ui->btSave, &QPushButton::clicked, this, &PatientView::onSaveInline);
    connect(ui->btRefresh, &QPushButton::clicked, this, &PatientView::refresh);

    refresh();
}

PatientView::~PatientView()
{
    delete ui;
}

void PatientView::refresh()
{
    if (!m_model)
        return;

    m_model->select();
    updateCount();
}

void PatientView::updateCount()
{
    const int rows = m_model->rowCount();
    if (rows == 0)
        ui->labelCount->setText("共 0 条记录（无匹配结果）");
    else
        ui->labelCount->setText(QString("共 %1 条记录").arg(rows));
}

QString PatientView::currentPatientId() const
{
    const QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid())
        return QString();
    return m_model->data(m_model->index(index.row(), 0)).toString();
}

void PatientView::onSearch()
{
    const QString keyword = ui->editSearch->text().trimmed();

    if (keyword.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        QString safe = keyword;
        safe.replace('\'', "''"); // 处理单引号，避免拼出非法 SQL
        const QString pattern = QString("%") + safe + QString("%");
        m_model->setFilter(QString("NAME LIKE '%1' OR ID_CARD LIKE '%1'").arg(pattern));
    }

    refresh();

    if (!keyword.isEmpty() && m_model->rowCount() == 0)
        QMessageBox::information(this, "查询结果", "没有找到匹配的患者记录。");
}

void PatientView::onClearFilter()
{
    ui->editSearch->clear();
    m_model->setFilter(QString());
    refresh();
}

void PatientView::onAdd()
{
    PatientDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void PatientView::onEdit()
{
    const QString id = currentPatientId();
    if (id.isEmpty()) {
        QMessageBox::information(this, "提示", "请先在表格中选择一条患者记录。");
        return;
    }

    PatientDialog dialog(id, this);
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void PatientView::onDelete()
{
    const QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "提示", "请先在表格中选择要删除的患者。");
        return;
    }

    const QString name = m_model->data(m_model->index(index.row(), 2)).toString();
    const QString idCard = m_model->data(m_model->index(index.row(), 1)).toString();

    const QMessageBox::StandardButton answer =
        QMessageBox::question(this, "删除确认",
                              QString("确定删除患者「%1」（身份证 %2）吗？\n删除后不可恢复。")
                                  .arg(name, idCard),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (answer != QMessageBox::Yes)
        return;

    m_model->removeRow(index.row());
    if (!m_model->submitAll()) {
        QMessageBox::critical(this, "删除失败", m_model->lastError().text());
        m_model->revertAll();
    }

    refresh();
}

void PatientView::onSaveInline()
{
    if (m_model->submitAll()) {
        refresh();
        QMessageBox::information(this, "保存成功", "表格中的修改已写入数据库。");
    } else {
        QMessageBox::critical(this, "保存失败", m_model->lastError().text());
        m_model->revertAll();
    }
}
