#ifndef CXTEST_H
#define CXTEST_H
#include "session.h"
#include <QWidget>
#include <QPaintEvent>
#include <QPainter>
namespace Ui {
class CxTest;
}

class CxTest : public QWidget
{
    Q_OBJECT

public:
    explicit CxTest(QWidget *parent = nullptr);
    ~CxTest();

private slots:
    void on_pushButton_test_network_clicked();
signals:
    void signalUnitTest();
private:
    virtual void paintEvent(QPaintEvent *e) override;
private:
    Ui::CxTest *ui;
    session *m_session = nullptr;
};

#endif // CXTEST_H
