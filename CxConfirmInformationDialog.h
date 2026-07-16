#ifndef CXCONFIRMINFORMATIONDIALOG_H
#define CXCONFIRMINFORMATIONDIALOG_H

#include <QWidget>
#include <QObject>
#include <QPainter>
#include <QEvent>

namespace Ui {
class CxConfirmInformationDialog;
}

class CxConfirmInformationDialog : public QWidget
{
    Q_OBJECT

public:
    explicit CxConfirmInformationDialog(QWidget *parent = nullptr);
    ~CxConfirmInformationDialog();
public:
    void setRoomID(QString real);
    void setKWH(double real);
    void setFilename(QString real);
    void setSessionID(unsigned long long session_id);

public:
    unsigned long long getSessionID();

signals:
    void signalConfirm(QString, double, CxConfirmInformationDialog *);
protected:
    virtual bool eventFilter(QObject *object, QEvent *evnet) override;
private slots:
    void on_pushButton_confirm_clicked();

    void on_pushButton_cancel_clicked();

    void on_pushButton_check_image_clicked();

private:
    Ui::CxConfirmInformationDialog *ui;
    QString m_filename;
    unsigned long long m_session_id;
};

#endif // CXCONFIRMINFORMATIONDIALOG_H
