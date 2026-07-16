#ifndef CXFULLSCREENSHOWIMAGE_H
#define CXFULLSCREENSHOWIMAGE_H
#include <QWidget>
#include <QImage>
#include <QPainter>
#include <QMouseEvent>
class CxFullScreenShowImage:public QWidget
{
    Q_OBJECT
public:
    CxFullScreenShowImage(QString img_path);
    virtual ~CxFullScreenShowImage();

protected:
    virtual void paintEvent(QPaintEvent *) override;
    virtual void mousePressEvent(QMouseEvent *e) override;

    QImage m_image;

};

#endif // CXFULLSCREENSHOWIMAGE_H
