#ifndef CXUSERINFORMATTIONITEM_H
#define CXUSERINFORMATTIONITEM_H

#include <QWidget>
#include <QPaintEvent>
#include <QPainter>
#include <QColor>
#include "database.h"
namespace Ui {
class CxUserInformattionItem;
}

class CxUserInformattionItem : public QWidget
{
    Q_OBJECT

public:
    explicit CxUserInformattionItem(QWidget *parent = nullptr);
    ~CxUserInformattionItem();
public:
    void setBackgroundColor(QColor color);
    void setRoomId(QString room_id);
    void setTime(QDateTime d);
    void setKWH(int kwh);
    void setCreateAt(unsigned long long session_id);
    void setBillRecord(database::BillRecord item);

public:
    database::BillRecord &getBillRecord();
    QString getRoomId();
    QString getDate();
    int getKWH();
protected:
protected:
    virtual bool eventFilter(QObject *object, QEvent *e) override;
    virtual void paintEvent(QPaintEvent *e) override;
private slots:
    void on_pushButton_open_camera_photo_clicked();

private:
    Ui::CxUserInformattionItem *ui;
    QColor m_background_color = QColor(254, 254, 254, 200);
private:
    database::BillRecord m_bill_record;
};

#endif // CXUSERINFORMATTIONITEM_H
