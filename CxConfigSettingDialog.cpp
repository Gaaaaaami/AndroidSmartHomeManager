#include "CxConfigSettingDialog.h"
#include "ui_CxConfigSettingDialog.h"
#include "cxiniconfigmanager.h"  // 包含INI配置管理器头文件
#include <QMessageBox>
#include <QDoubleValidator>
#include <QRegularExpressionValidator>

CxConfigSettingDialog::CxConfigSettingDialog(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxConfigSettingDialog)
{
    ui->setupUi(this);

    // 设置电费输入框的验证器（只允许数字和小数点）
    ui->lineEdit_unit->setValidator(new QDoubleValidator(0.0, 9999.99, 2, this));

    // 设置手机号输入框的验证器（11位数字，可为空）
    ui->lineEdit_phone->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^$|^[1-9]\\d{10}$"), this)
        );

    // 加载现有配置
    loadConfig();
}

CxConfigSettingDialog::~CxConfigSettingDialog()
{
    delete ui;
}

// 加载配置到UI
void CxConfigSettingDialog::loadConfig()
{
    CxIniConfigManager* config = CxIniConfigManager::instance();

    // 加载电费
    double fee = config->getElectricityFee();
    ui->lineEdit_unit->setText(QString::number(fee, 'f', 2));  // 保留两位小数

    // 加载手机号
    QString phone = config->getPhoneNumber();
    ui->lineEdit_phone->setText(phone);
}

// 验证输入数据
bool CxConfigSettingDialog::validateInput()
{
    // 验证电费
    bool ok;
    double fee = ui->lineEdit_unit->text().toDouble(&ok);
    if (!ok || fee < 0.0) {
        QMessageBox::warning(this, "输入错误", "电费必须是大于等于0的数字！");
        ui->lineEdit_unit->selectAll();
        ui->lineEdit_unit->setFocus();
        return false;
    }

    // 验证手机号（如果不为空）
    QString phone = ui->lineEdit_phone->text().trimmed();
    if (!phone.isEmpty() && phone.length() != 11) {
        QMessageBox::warning(this, "输入错误", "手机号必须是11位数字！");
        ui->lineEdit_phone->selectAll();
        ui->lineEdit_phone->setFocus();
        return false;
    }

    return true;
}

void CxConfigSettingDialog::on_pushButton_confirm_clicked()
{
    // 验证输入
    if (!validateInput()) {
        return;
    }

    CxIniConfigManager* config = CxIniConfigManager::instance();

    // 保存电费
    double fee = ui->lineEdit_unit->text().toDouble();
    config->setElectricityFee(fee);

    // 保存手机号（去除首尾空格）
    QString phone = ui->lineEdit_phone->text().trimmed();
    config->setPhoneNumber(phone);

    // 提示保存成功
    QMessageBox::information(this, "保存成功", "配置已保存到INI文件！");

    // 关闭对话框
    this->close();
}

void CxConfigSettingDialog::on_pushButton_cancel_clicked()
{
    // 放弃修改，重新加载原有配置
    loadConfig();

    // 关闭对话框
    this->close();
}