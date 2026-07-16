#ifndef CXDATAMANAGER_H
#define CXDATAMANAGER_H

#include <QWidget>
#include <QEvent>
#include <QPainter>
#include <QFile>
#include "database.h"

namespace Ui {
class CxDataManager;
}

class CxDataManager : public QWidget
{
    Q_OBJECT

public:
    explicit CxDataManager(QWidget *parent = nullptr);
    ~CxDataManager();
public:

    void setDate(QDateTime date);
signals:
    void signalAddData(database::BillRecord b);
    void signalClose();


private slots:
    void on_pushButton_cancel_clicked();

    void on_pushButton_confirm_clicked();

private:
    Ui::CxDataManager *ui;
};

#endif // CXDATAMANAGER_H
