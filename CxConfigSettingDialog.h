#ifndef CXCONFIGSETTINGDIALOG_H
#define CXCONFIGSETTINGDIALOG_H

#include <QWidget>

namespace Ui {
class CxConfigSettingDialog;
}

class CxConfigSettingDialog : public QWidget
{
    Q_OBJECT

public:
    explicit CxConfigSettingDialog(QWidget *parent = nullptr);
    ~CxConfigSettingDialog();

    // 加载配置到UI
    void loadConfig();

private slots:
    void on_pushButton_confirm_clicked();
    void on_pushButton_cancel_clicked();

private:
    Ui::CxConfigSettingDialog *ui;

    // 验证输入数据
    bool validateInput();
};

#endif // CXCONFIGSETTINGDIALOG_H