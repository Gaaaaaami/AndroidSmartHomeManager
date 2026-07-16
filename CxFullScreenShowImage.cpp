#include "CxFullScreenShowImage.h"
#include <QApplication>
#include <QScreen>
CxFullScreenShowImage::CxFullScreenShowImage(QString img_path) : m_image(img_path){

}
CxFullScreenShowImage::~CxFullScreenShowImage(){}

void CxFullScreenShowImage::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.drawImage(0,0,m_image.scaled(this->size()));
}
void CxFullScreenShowImage::mousePressEvent(QMouseEvent *e)
{
    this->close();
}
