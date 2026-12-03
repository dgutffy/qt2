#include "patientdialog.h"
#include "ui_patientdialog.h"

#include <QDate>
#include <QMessageBox>
#include <QRegExp>
#include <QSqlError>
#include <QSqlQuery>

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PatientDialog)
{
    ui->setupUi(this);
    setWindowTitle("新增患者信息");

    connect(ui->btSave, &QPushButton::clicked, this, &PatientDialog::onSave);
    connect(ui->btCancel, &QPushButton::clicked, this, &QDialog::reject);
}

PatientDialog::PatientDialog(const QString &patientId, QWidget *parent)
    : PatientDialog(parent)
{
    m_id = patientId;
    setWindowTitle("修改患者信息");
    loadPatient(patientId);
}

PatientDialog::~PatientDialog()
{
    delete ui;
}

void PatientDialog::loadPatient(const QString &patientId)
{
    QSqlQuery query;
    query.prepare("SELECT ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE "
                  "FROM Patient WHERE ID = ?");
    query.addBindValue(patientId);

    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this, "提示", "未找到该患者记录，可能已被删除。");
        return;
    }

    ui->editIdCard->setText(query.value(0).toString());
    ui->editName->setText(query.value(1).toString());
    ui->cbSex->setCurrentIndex(query.value(2).toInt() == 1 ? 1 : 0);

    const QDate dob = QDate::fromString(query.value(3).toString(), "yyyy-MM-dd");
    if (dob.isValid())
        ui->dateDob->setDate(dob);

    ui->spinHeight->setValue(query.value(4).toDouble());
    ui->spinWeight->setValue(query.value(5).toDouble());
    ui->editMobile->setText(query.value(6).toString());
    ui->spinAge->setValue(query.value(7).toInt());
}

bool PatientDialog::idCardExists(const QString &idCard) const
{
    QSqlQuery query;
    if (m_id.isEmpty()) {
        query.prepare("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ?");
        query.addBindValue(idCard);
    } else {
        query.prepare("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?");
        query.addBindValue(idCard);
        query.addBindValue(m_id);
    }

    if (!query.exec() || !query.next())
        return false;

    return query.value(0).toInt() > 0;
}

void PatientDialog::onSave()
{
    const QString idCard = ui->editIdCard->text().trimmed();
    const QString name = ui->editName->text().trimmed();
    const QString mobile = ui->editMobile->text().trimmed();

    // 必填字段校验
    if (idCard.isEmpty()) {
        QMessageBox::warning(this, "校验失败", "身份证号不能为空。");
        ui->editIdCard->setFocus();
        return;
    }
    if (name.isEmpty()) {
        QMessageBox::warning(this, "校验失败", "姓名不能为空。");
        ui->editName->setFocus();
        return;
    }
    if (!mobile.isEmpty()) {
        QRegExp reg("^[0-9]{11}$");
        if (!reg.exactMatch(mobile)) {
            QMessageBox::warning(this, "校验失败", "手机号应为 11 位数字，或留空。");
            ui->editMobile->setFocus();
            return;
        }
    }
    // 身份证唯一性校验（表结构里没有 UNIQUE 约束，只能在这里查）
    if (idCardExists(idCard)) {
        QMessageBox::warning(this, "校验失败",
                             "身份证号 " + idCard + " 已存在，不能重复录入。");
        ui->editIdCard->setFocus();
        return;
    }

    const int sex = ui->cbSex->currentIndex() == 1 ? 1 : 0;
    const QString dob = ui->dateDob->date().toString("yyyy-MM-dd");

    if (m_id.isEmpty()) {
        // 新增：Patient.ID 是文本主键、没有自增，这里取“最大数字 ID + 1”
        QSqlQuery maxQuery;
        maxQuery.exec("SELECT IFNULL(MAX(CAST(ID AS INTEGER)), 0) + 1 FROM Patient");
        const int nextId = maxQuery.next() ? maxQuery.value(0).toInt() : 1;

        QSqlQuery insert;
        insert.prepare("INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                       "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now', 'localtime'))");
        insert.addBindValue(QString::number(nextId));
        insert.addBindValue(idCard);
        insert.addBindValue(name);
        insert.addBindValue(sex);
        insert.addBindValue(dob);
        insert.addBindValue(ui->spinHeight->value());
        insert.addBindValue(ui->spinWeight->value());
        insert.addBindValue(mobile);
        insert.addBindValue(ui->spinAge->value());

        if (!insert.exec()) {
            QMessageBox::critical(this, "保存失败", insert.lastError().text());
            return;
        }
    } else {
        QSqlQuery update;
        update.prepare("UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, "
                       "HEIGHT = ?, WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?");
        update.addBindValue(idCard);
        update.addBindValue(name);
        update.addBindValue(sex);
        update.addBindValue(dob);
        update.addBindValue(ui->spinHeight->value());
        update.addBindValue(ui->spinWeight->value());
        update.addBindValue(mobile);
        update.addBindValue(ui->spinAge->value());
        update.addBindValue(m_id);

        if (!update.exec()) {
            QMessageBox::critical(this, "保存失败", update.lastError().text());
            return;
        }
        if (update.numRowsAffected() == 0) {
            QMessageBox::warning(this, "保存失败", "没有记录被更新，该患者可能已被删除。");
            return;
        }
    }

    accept();
}
