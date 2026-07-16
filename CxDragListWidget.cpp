#include "CxDragListWidget.h"
#include "ui_CxDragListWidget.h"
#include <QApplication>
CxDragListWidget::CxDragListWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxDragListWidget),
    m_timer(this)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_AcceptTouchEvents);
    this->setWindowFlag(Qt::FramelessWindowHint);
    this->m_control_elapsed_timer.invalidate();

    this->m_contain = new QWidget(this);
    this->m_contain->setStyleSheet("background:transparent;") ;
    this->m_contain_vbox_layout = new QVBoxLayout(this->m_contain);
    this->m_contain_vbox_layout->setObjectName("QVBoxLayoutContain");
    this->m_contain->setLayout(this->m_contain_vbox_layout);
    QObject::connect(&m_timer,
                     &QTimer::timeout,
                     this,
                     &CxDragListWidget::startFling);

}

CxDragListWidget::~CxDragListWidget()
{
    delete ui;
}

void CxDragListWidget::setContentsMargins(int x, int y, int w, int h)
{
    this->m_contain_vbox_layout->setContentsMargins(x,y,w,h);
}

void CxDragListWidget::setSpacing(int value)
{
    this->m_contain_vbox_layout->setSpacing(value);
}

void CxDragListWidget::push(QWidget *widget)
{
    this->m_contain_vbox_layout->addWidget(widget);
    this->updateItemHeight();
}

void CxDragListWidget::remove(QWidget *widget)
{
    this->m_contain_vbox_layout->removeWidget(widget);
    widget->setParent(nullptr);
    widget->deleteLater();
    this->updateItemHeight();
    if(this->m_contain->geometry().height() <= this->height())
    {
        this->m_contain->move(0, 0);
    }
}

void CxDragListWidget::updateItemHeight()
{
    int height = caculateItemHeight();
    this->m_contain->setFixedHeight(height);
}

void CxDragListWidget::clearAll()
{
    for(auto it : this->m_contain->children())
    {
        auto t = dynamic_cast<QWidget *>(it);
        if(t)
        {
            t->deleteLater();
        }
    }
}

QObjectList CxDragListWidget::list()
{
    QObjectList list;
    for(auto it : this->m_contain->children())
    {
        if(it->objectName() != "QVBoxLayoutContain")
        {
            list.push_back(it);
        }
    }
    return list;
}

bool CxDragListWidget::event(QEvent *event)
{

    if(QEvent::MouseButtonPress == event->type())
    {
        auto m = dynamic_cast<QMouseEvent *>(event);
        this->m_press  =true;
        this->m_move = false;
        this->m_press_point = m->pos();
        this->m_last_point = m->pos();
        this->m_last_point_time_record = 0;
        this->m_velocity = 0.0;
        this->m_timer.stop();
        this->m_control_elapsed_timer.start();
        this->m_after_press_widget_point = this->m_contain->pos();
        return true;
    }
    else if(QEvent::MouseButtonRelease == event->type())
    {
        auto m = dynamic_cast<QMouseEvent *>(event);
        this->m_press  =false;
        this->m_control_elapsed_timer.invalidate();
        if(abs(this->m_velocity) >= 2 && this->m_contain->height() > this->height())
        {
            this->m_timer.start(16);
        }

        if(!m_move)
        {
            auto pos = this->m_contain->mapFromParent(m->pos());
            auto list = this->m_contain->children();

            for(auto it : list)
            {
                auto w = dynamic_cast<QWidget*>(it);
                if(w && w->geometry().contains(pos))
                {
                    this->OnClickItem(w);
                    break;
                }
            }
        }

        return true;
    }
    else if(QEvent::MouseMove == event->type() && this->m_contain->height() > this->height())
    {
        auto m = dynamic_cast<QMouseEvent *>(event);
        auto elapsed = this->m_control_elapsed_timer.elapsed() - this->m_last_point_time_record;
        if(elapsed >= 32 && abs(m->pos().y() - this->m_last_point.y()) >= 2)
        {
            this->m_move = true;
            qreal pixel_distance = m->pos().y() - this->m_last_point.y();
            qreal inc = pixel_distance / QApplication::primaryScreen()->physicalDotsPerInch();
            qreal cm = inc * 2.54;
            this->m_velocity = cm / (double(elapsed) / 1000.0);    /** < 求速度、单位是秒 */
            this->m_last_point_time_record = this->m_control_elapsed_timer.elapsed(); /** < 更新时间 */
        }
        this->m_last_point = m->pos();
        int press_point = this->m_press_point.y() - this->m_after_press_widget_point.y();



        int y = m->pos().y() - press_point;
        if(y > 0)
        {
            y = 0;
        }

        if(y+this->m_contain->height() < this->height())
        {
            y = this->height() - this->m_contain->height();
        }

        this->m_contain->move(0, y);
        return true;
    }
    else if(QEvent::Resize == event->type())
    {
        auto m = dynamic_cast<QResizeEvent *>(event);
        this->m_contain->resize(m->size().width(), this->m_contain->height());
    }

    return QWidget::event(event);
}

int CxDragListWidget::caculateItemHeight()
{
    auto list = this->m_contain->children();
    int h = 0;

    for(auto it : list)
    {
        auto w = dynamic_cast<QWidget*>(it);
        if(w)
        {
            int spacing = this->m_contain_vbox_layout->spacing() + this->m_contain_vbox_layout->contentsMargins().top() + this->m_contain_vbox_layout->contentsMargins().bottom();
            h += w->height() + spacing;
        }
    }

    return h;
}

void CxDragListWidget::startFling()
{
    const qreal deceleration = 0.92;   // 每帧减速 8%（手感最好）
    qreal dpi = QApplication::primaryScreen()->physicalDotsPerInch();
    qreal pixelsPerSec = this->m_velocity * (dpi / 2.54);
    int deltaPixels = static_cast<int>(pixelsPerSec * (m_play_ms / 1000.0));

    int y = this->m_contain->y() + deltaPixels;
    if(y > 0)
    {
        y = 0;
        this->m_timer.stop();
    }
    if(y+this->m_contain->height() < this->height())
    {
        y = this->height() - this->m_contain->height();
        this->m_timer.stop();
    }
    this->m_contain->move(0, y);
    this->m_velocity *= deceleration;

    if(abs(this->m_velocity) < 0.01)
    {
        this->m_timer.stop();
    }

}

void CxDragListWidget::OnClickItem(QWidget *w)
{
    emit this->signalOnClickItem(w);
}
