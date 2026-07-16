#include "CxConfirmInformationDialog.h"
#include "ui_CxConfirmInformationDialog.h"

#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QStandardPaths>
#include <QFile>

#include <QScreen>

CxConfirmInformationDialog::CxConfirmInformationDialog(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxConfirmInformationDialog)
{
    ui->setupUi(this);
}

CxConfirmInformationDialog::~CxConfirmInformationDialog()
{
    delete ui;
}

void CxConfirmInformationDialog::setRoomID(QString real)
{
    this->ui->lineEdit_room_id->setPlaceholderText(real);
    this->ui->lineEdit_room_id->setProperty("room_id", real);
}

void CxConfirmInformationDialog::setKWH(double real)
{
    this->ui->lineEdit_used_kwh->setPlaceholderText(QString::number(real, 'f', 1));
    this->ui->lineEdit_used_kwh->setProperty("kwh", real);
}

void CxConfirmInformationDialog::setFilename(QString real)
{
    this->m_filename = real;
}

void CxConfirmInformationDialog::setSessionID(unsigned long long session_id)
{
    this->m_session_id = session_id;
}

unsigned long long CxConfirmInformationDialog::getSessionID()
{
    return this->m_session_id;
}

bool CxConfirmInformationDialog::eventFilter(QObject *object, QEvent *e)
{

    if(QEvent::Paint == e->type())
    {
        QWidget *widget = dynamic_cast<QWidget *>(object);
        QPainter painter(widget);
        painter.setBrush(Qt::red);
        painter.drawRect(0, 0 ,widget->size().width(), widget->size().height());

        ///this->m_filename = "IMG_20240121_053537.jpg";

        // 1. 找图片（保留路径兜底，避免读不到）
        QString filePath;
        for (const QString &path : QStandardPaths::standardLocations(QStandardPaths::AppDataLocation)) {
            QString tryPath = path + "/temp_photo/" + m_filename;
            if (QFile::exists(tryPath)) {
                filePath = tryPath;
                break;
            }
        }
        if (filePath.isEmpty()) {
            qDebug() << "❌ 图片不存在";
            return false;
        }


        QImage img(filePath);
        painter.drawImage(0, 0, img.scaled(widget->width(), widget->height()));


    }
    else if(QEvent::MouseButtonPress == e->type())
    {
        QWidget *widget = dynamic_cast<QWidget *>(object);
        widget->close();
    }

    return false;
}

void CxConfirmInformationDialog::on_pushButton_confirm_clicked()
{
    QString room_id = this->ui->lineEdit_room_id->property("room_id").toString();
    double kwh = this->ui->lineEdit_used_kwh->property("kwh").toDouble();
    if(!this->ui->lineEdit_room_id->text().isEmpty())
    {
        //如果用户输入了room_id，优先使用用户输入的值
        room_id = this->ui->lineEdit_room_id->text();
    }
    if(!this->ui->lineEdit_used_kwh->text().isEmpty())
    {
        //如果用户输入了kwh，优先使用用户输入的值
        kwh = this->ui->lineEdit_used_kwh->text().toDouble();
    }

    emit this->signalConfirm(room_id, kwh, this);
    this->close();
}


void CxConfirmInformationDialog::on_pushButton_cancel_clicked()
{
    this->close();
}


void CxConfirmInformationDialog::on_pushButton_check_image_clicked()
{
    QWidget *widget = new QWidget();
    widget->setAttribute(Qt::WA_DeleteOnClose);
    widget->installEventFilter(this);
    widget->resize(QApplication::primaryScreen()->size());
    widget->show();
}