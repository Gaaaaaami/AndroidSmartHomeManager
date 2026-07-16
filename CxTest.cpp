#include "CxTest.h"
#include "ui_CxTest.h"
#include <QStandardPaths>
#include <QDir>
CxTest::CxTest(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxTest)
{
    ui->setupUi(this);
}

CxTest::~CxTest()
{
    delete ui;
}

#include <QImage>
#include <QPainter>
#include <QFont>
#include <QColor>
#include <QRect>


// 使用示例：
// int main() {
//     QImage billImage = drawElectricityBillToImage(
//         800, 600,              // 宽高
//         "502",                 // 房号
//         "DG-502",              // 电表号
//         "李四",                // 租客名
//         15000.5,               // 上期读数
//         15300.8,               // 本期读数
//         300.3,                 // 用电度数
//         0.68,                  // 单价
//         204.20,                // 电费小计
//         15.00,                 // 公摊费用
//         219.20,                // 总费用
//         "2026.05.01",          // 账期开始
//         "2026.05.31",          // 账期结束
//         "2026.06.10",          // 缴费截止
//         "139****9999"          // 房东电话
//         );

//     billImage.save("electricity_bill.png");  // 保存为图片文件

//     return 0;
// }
void CxTest::paintEvent(QPaintEvent *e)
{

}


void CxTest::on_pushButton_test_network_clicked()
{
    emit this->signalUnitTest();
}

