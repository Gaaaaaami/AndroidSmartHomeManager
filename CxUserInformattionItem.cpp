#include "CxUserInformattionItem.h"
#include "ui_CxUserInformattionItem.h"
#include <QDateTime>
#include <QStandardPaths>
#include <QFile>

CxUserInformattionItem::CxUserInformattionItem(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxUserInformattionItem)
{
    ui->setupUi(this);
}

CxUserInformattionItem::~CxUserInformattionItem()
{
    delete ui;
}

void CxUserInformattionItem::setBackgroundColor(QColor color)
{
    this->m_background_color = color;
}

void CxUserInformattionItem::setRoomId(QString room_id)
{
    this->ui->label_room_id->setText(room_id);
}

void CxUserInformattionItem::setTime(QDateTime d)
{
    QString m = d.toString("yyyy-MM");
    this->ui->label_time->setText(m);
}

void CxUserInformattionItem::setKWH(int kwh)
{
    this->ui->label_kwh->setText(QString::number(kwh) + "/kwh");
}

void CxUserInformattionItem::setCreateAt(unsigned long long session_id)
{
    this->m_bill_record.created_at = session_id;
}

void CxUserInformattionItem::setBillRecord(database::BillRecord item)
{
    this->m_bill_record = item;
}

database::BillRecord &CxUserInformattionItem::getBillRecord()
{
    return this->m_bill_record;
}

QString CxUserInformattionItem::getRoomId()
{
    return this->ui->label_room_id->text();
}

QString CxUserInformattionItem::getDate()
{
    return this->ui->label_time->text();
}

int CxUserInformattionItem::getKWH()
{
    return this->ui->label_kwh->text().split("/").at(0).toInt();
}

void CxUserInformattionItem::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    painter.setPen(Qt::transparent);
    painter.setBrush(this->m_background_color);
    painter.drawRect(this->rect());

}

bool CxUserInformattionItem::eventFilter(QObject *object, QEvent *e)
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

            QString room_id = this->getRoomId();
            QString  date = this->getDate();

            QString dst_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            QString tryPath = dst_path + "/history/" + room_id  + "/" + date + "/" + QString::number(this->m_bill_record.created_at) + ".jpg";

            ///qDebug() << tryPath;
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

void CxUserInformattionItem::on_pushButton_open_camera_photo_clicked()
{


    QWidget *widget = new QWidget();
    widget->setAttribute(Qt::WA_DeleteOnClose);
    widget->installEventFilter(this);
    widget->resize(QApplication::primaryScreen()->size());
    widget->show();

}



