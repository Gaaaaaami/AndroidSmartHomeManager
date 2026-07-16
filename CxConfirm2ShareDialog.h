#ifndef CXCONFIRM2SHAREDIALOG_H
#define CXCONFIRM2SHAREDIALOG_H

#include <QWidget>

namespace Ui {
class CxConfirm2ShareDialog;
}
class CxHome;
class CxConfirm2ShareDialog : public QWidget
{
    Q_OBJECT

public:
    explicit CxConfirm2ShareDialog(QWidget *parent = nullptr);
    ~CxConfirm2ShareDialog();
public:
    void setFileName(QString filename);
signals:
    void signalShare(QStringList);
private slots:
    void on_pushButton_wechat_share_clicked();

    void on_pushButton_check_bill_clicked();

    void on_pushButton_cancel_clicked();

private:
    Ui::CxConfirm2ShareDialog *ui;

    QString m_filename;
};

#endif // CXCONFIRM2SHAREDIALOG_H
