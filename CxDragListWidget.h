#ifndef CXDRAGLISTWIDGET_H
#define CXDRAGLISTWIDGET_H
#include <QElapsedTimer>
#include <QWidget>
#include <QEvent>
#include <QTimer>
#include <QLineF>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QObjectList>
namespace Ui {
class CxDragListWidget;
}

class CxDragListWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CxDragListWidget(QWidget *parent = nullptr);
    ~CxDragListWidget();
public:
    void setContentsMargins(int x, int y, int w , int h);
    void setSpacing(int value);
    void push(QWidget *);
    void remove(QWidget *);
    void updateItemHeight();
    void clearAll();
public:
    QObjectList list();
protected:
    virtual bool event(QEvent *event) override;
protected:
    virtual int caculateItemHeight();
    virtual void startFling();
    virtual void OnClickItem(QWidget *w);
signals:
    void signalOnClickItem(QWidget *);
private:
    Ui::CxDragListWidget *ui;
private:
    bool m_press = false;
    bool m_move = false;
    QPoint m_press_point;
    QPoint m_last_point;
    QPoint m_after_press_widget_point;
    QElapsedTimer m_control_elapsed_timer;
    qint64 m_last_point_time_record;
    double m_velocity;
private:
    QTimer m_timer;
    QWidget *m_contain;
    QVBoxLayout *m_contain_vbox_layout;
private:
    int m_play_ms = 32;
};

#endif // CXDRAGLISTWIDGET_H
