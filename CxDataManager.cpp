#include "CxDataManager.h"
#include "ui_CxDataManager.h"
#include <QMessageBox>
CxDataManager::CxDataManager(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxDataManager)
{
    ui->setupUi(this);
}

CxDataManager::~CxDataManager()
{
    delete ui;
}

void CxDataManager::setDate(QDateTime date)
{
    this->ui->dateEdit->setDateTime(date);
}

void CxDataManager::on_pushButton_cancel_clicked()
{
    emit this->signalClose();
}

void CxDataManager::on_pushButton_confirm_clicked()
{

    if(this->ui->lineEdit_room_id->text().isEmpty())
    {
        QMessageBox::information(nullptr,"错误","房间号不能为空", QMessageBox::StandardButton::Ok);
        return;
    }

    QString m = this->ui->dateEdit->dateTime().toString("yyyy-MM");
    database::BillRecord b;
    memset(&b, 0, sizeof(b));
    b.created_at = QDateTime::currentDateTime().toSecsSinceEpoch();
    strcpy(b.record_month, m.toUtf8().data());
    strcpy(b.room_id, this->ui->lineEdit_room_id->text().toUtf8().data());
    b.elec_end = this->ui->spinBox_kwh->text().toInt();
    emit this->signalAddData(b);
    emit this->signalClose();
}

