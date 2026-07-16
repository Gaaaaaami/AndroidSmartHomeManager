#include "CxConfirm2ShareDialog.h"
#include "ui_CxConfirm2ShareDialog.h"
#include <QStandardPaths>
#include "CxFullScreenShowImage.h"
CxConfirm2ShareDialog::CxConfirm2ShareDialog(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxConfirm2ShareDialog)
{
    ui->setupUi(this);
}

CxConfirm2ShareDialog::~CxConfirm2ShareDialog()
{
    delete ui;
}

void CxConfirm2ShareDialog::setFileName(QString filename)
{
    this->m_filename = filename;
}

void CxConfirm2ShareDialog::on_pushButton_wechat_share_clicked()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QStringList list;
    list.push_back(path + "/" + this->m_filename);
    emit signalShare(list);
}


void CxConfirm2ShareDialog::on_pushButton_check_bill_clicked()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    CxFullScreenShowImage *d = new CxFullScreenShowImage(path + "/" + this->m_filename);
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->resize(QApplication::primaryScreen()->size());
    d->show();


}


void CxConfirm2ShareDialog::on_pushButton_cancel_clicked()
{
    this->close();
}

