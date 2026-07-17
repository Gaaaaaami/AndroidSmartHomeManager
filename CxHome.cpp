
#include "CxHome.h"
#include "ui_CxHome.h"
#include "CxUserInformattionItem.h"
#include "CxConfirmInformationDialog.h"
#include "CxConfirm2ShareDialog.h"
#include "CxConfigSettingDialog.h"
#include "CxIniConfigManager.h"

#include <thread>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif
#include <QStandardPaths>
#include <QFileDialog>
#include <QThread>


extern  void moveFile2DstSrc(QString src);


CxHome::CxHome(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CxHome)
{
    ui->setupUi(this);

    auto *shortcut = new QShortcut(QKeySequence(Qt::Key_T), this);
    shortcut->setContext(Qt::WindowShortcut); // ✅ 关键
    connect(shortcut, &QShortcut::activated,
            this, &CxHome::loadTestDialog);
    this->ui->widget_room_information_list->installEventFilter(this);


    this->ui->widget_top->hide();
    // this->ui->pushButton_create_Bill->hide();
    // this->ui->pushButton_back->hide();

    this->m_drag_main_list_widget = new CxDragListWidget(this->ui->widget_room_information_list);
    this->m_drag_main_list_widget->setContentsMargins(0, 0, 0, 0);
    this->m_drag_main_list_widget->setSpacing(5);
    this->initialize(); /** < 从数据库中取出资料插入 */

    QObject::connect(this->m_drag_main_list_widget, &CxDragListWidget::signalOnClickItem, this, [=] (QWidget *w){
        auto item = dynamic_cast<CxUserInformattionItem*>(w);
        if(item)
        {
            if(this->m_drag_sub_list_widget)
            {
                this->m_drag_sub_list_widget->close();
                this->m_drag_sub_list_widget = nullptr;
            }

            // this->ui->pushButton_create_Bill->show();
            // this->ui->pushButton_back->show();
            this->ui->widget_top->show();

            this->m_drag_main_list_widget->hide();
            this->m_drag_sub_list_widget = new CxDragListWidget(this->ui->widget_room_information_list);
            this->m_drag_sub_list_widget->resize(this->ui->widget_room_information_list->size());
            this->m_drag_sub_list_widget->setAttribute(Qt::WA_DeleteOnClose);

            this->m_drag_sub_list_widget->setContentsMargins(0,0,0,0);
            this->m_drag_sub_list_widget->setSpacing(5);
            QString room_id = item->getRoomId();

            this->m_current_select_room_id = room_id;

            this->ui->label_title->setText(room_id + "房间的信息:");

            std::vector<database::BillRecord> results;
            database::instance().search_by_room("DATA", room_id.toUtf8().data(), results);
            for(auto it : results)
            {
                CxUserInformattionItem *widget = new CxUserInformattionItem;
                widget->setBillRecord(it);
                widget->setFixedHeight(100);
                widget->setRoomId(QString::fromUtf8(it.room_id));
                widget->setTime( QDateTime::fromString(it.record_month, "yyyy-MM"));
                widget->setKWH(it.elec_end);
                this->m_drag_sub_list_widget->push(widget);
            }

            this->m_drag_sub_list_widget->show();
            this->m_drag_sub_list_widget->raise();
            this->ui->widget_bottom->hide();

            // this->ui->pushButton_manual_add->hide();
            // this->ui->pushButton_call_system_camera->hide();
        }

    });

    this->startTimer(100);

}

CxHome::~CxHome()
{
    delete ui;
}
QImage CxHome::drawElectricityBillToImage(
    int width ,
    int height ,

    // 基本信息
    const QString& roomNumber ,
    const QString& meterNumber,

    // 读数明细
    double previousReading ,
    double currentReading ,
    double electricityUsed ,
    double unitPrice ,

    // 费用明细
    double electricityFee,
    double sharedFee ,
    double totalFee ,

    // 账期信息
    const QString& periodStart ,
    const QString& periodEnd ,
    const QString& dueDate ,
    const QString& landlordPhone
    )
{
    // 创建图像
    QImage image(width, height, QImage::Format_ARGB32);
    image.fill(Qt::white);  // 填充白色背景

    QPainter p(&image);

    p.setRenderHint(QPainter::Antialiasing); // 抗锯齿，文字更平滑

    int x = 50;          // 左边距
    int y = 50;          // 当前绘制的垂直坐标
    int w = width - 100; // 内容宽度
    int lineH = 26;      // 统一的行高（严格控制）

    // --- 1. 标题 ---
    QFont fTitle;
    fTitle.setBold(true);
    fTitle.setPointSize(18);
    p.setFont(fTitle);
    p.setPen(Qt::black);
    p.drawText(x, y, "电费缴费通知单");
    y += 40; // 标题下方留白

    // --- 2. 基本信息 (房号/电表/租客) ---
    QFont fNormal;
    fNormal.setPointSize(11);
    p.setFont(fNormal);
    p.setPen(Qt::black);

    // 使用 drawText(Rect) 来确保文字不越界，并且垂直居中
    p.drawText(QRect(x, y, w/3, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("房号：%1").arg(roomNumber));
    // p.drawText(QRect(x + w/3, y, w/3, lineH), Qt::AlignLeft | Qt::AlignVCenter,
    //            QString("电表：%1").arg(meterNumber));
    // p.drawText(QRect(x + 2*w/3, y, w/3, lineH), Qt::AlignLeft | Qt::AlignVCenter,
    //            QString("租客：%1").arg(tenantName));
    y += lineH + 10; // 向下移动一行 + 额外间距

    // --- 3. 读数明细 ---
    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("上期读数：%1 度").arg(previousReading, 0, 'f', 1));
    y += lineH;

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("本期读数：%1 度").arg(currentReading, 0, 'f', 1));
    y += lineH;

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("用电度数：%1 度").arg(electricityUsed, 0, 'f', 1));
    y += lineH;

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("单价：%1 元/度").arg(unitPrice, 0, 'f', 3));
    y += lineH + 15;

    // --- 4. 分割线 ---
    int separatorGap = 8;
    p.setPen(QPen(QColor(220, 220, 220), 1));
    int lineY = y + separatorGap;
    p.drawLine(x, lineY, x + w, lineY);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(245, 245, 245));
    p.drawRect(x, y, w, separatorGap);
    p.drawRect(x, lineY + 1, w, separatorGap);

    y = lineY + 1 + separatorGap;

    // --- 5. 费用明细 ---
    p.setPen(Qt::black);

    // p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
    //            QString("电费小计：%1 元").arg(electricityFee, 0, 'f', 2));
    // y += lineH;

    // if (sharedFee > 0) {
    //     p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
    //                QString("公摊/线损：%1 元").arg(sharedFee, 0, 'f', 2));
    //     y += lineH + 10;
    // }

    // --- 6. 合计金额 ---
    int totalHeight = 36;
    p.setBrush(QColor(255, 250, 240));
    p.setPen(Qt::NoPen);
    p.drawRect(x, y, w, totalHeight);

    QFont fTotal;
    fTotal.setBold(true);
    fTotal.setPointSize(14);
    p.setFont(fTotal);
    p.setPen(QColor(200, 60, 0));
    p.drawText(QRect(x, y, w, totalHeight), Qt::AlignRight | Qt::AlignVCenter,
               QString("应付合计：%1 元").arg(totalFee, 0, 'f', 2));

    y += totalHeight + 20;

    // --- 7. 底部信息 ---
    QFont fFoot;
    fFoot.setPointSize(10);
    p.setFont(fFoot);
    p.setPen(QColor(120, 120, 120));

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("账期：%1 ~ %2").arg(periodStart).arg(periodEnd));
    y += lineH;

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("缴费截止：%1").arg(dueDate));
    y += lineH;

    p.drawText(QRect(x, y, w, lineH), Qt::AlignLeft | Qt::AlignVCenter,
               QString("房东电话：%1").arg(landlordPhone));
    y += lineH + 10;

    // --- 8. 备注 ---
    p.setPen(QColor(180, 180, 180));
    QFont fRemark;
    fRemark.setPointSize(9);
    p.setFont(fRemark);
    p.drawText(x, y + 20, "* 本单据为电费结算收据，非税务机关监制发票。");
    p.drawText(x, y + 38, "* 对读数有异议，请在3日内联系房东核对。");

    return image;
}

void CxHome::initialize()
{
    std::vector<database::BillRecord> results;
    database::instance().get_distinct_rooms("DATA", results);
    for(auto it : results)
    {
        this->insert(it, false);
    }
}

void CxHome::insert(const database::BillRecord &m, bool write_to_database)
{

    bool has_data = false;

    auto list = this->m_drag_main_list_widget->list();
    for(auto it : list)
    {
        auto p = dynamic_cast<CxUserInformattionItem *>(it);
        if(p)
        {
            if(strcmp(m.room_id, p->getRoomId().toUtf8().data()) == 0)
            {
                QDateTime time = QDateTime::fromString(m.record_month, "yyyy-MM");
                if(time.toSecsSinceEpoch() >= QDateTime::fromString(p->getDate(), "yyyy-MM").toSecsSinceEpoch())
                {
                    p->setRoomId(QString::fromUtf8(m.room_id));
                    p->setTime(time);
                    p->setKWH(m.elec_end);
                }
                has_data = true;
            }
        }
    }
    if(!has_data)
    {
        CxUserInformattionItem *widget = new CxUserInformattionItem;
        widget->setCreateAt(m.created_at);
        widget->setBillRecord(m);
        widget->setFixedHeight(100);
        widget->setRoomId(QString::fromUtf8(m.room_id));
        widget->setTime( QDateTime::fromString(m.record_month, "yyyy-MM"));
        widget->setKWH(m.elec_end);
        this->m_drag_main_list_widget->push(widget);
    }

    if(write_to_database)
    {
        multiThread2SaveDatabase(m);    /** < 多线程的形式存到数据库 */
    }
}

void CxHome::sendImage2Server(QString image_path, QString ipv4, unsigned short port)
{

    QThread *thread = new QThread(this);
    session *m = new session;
    m->moveToThread(thread);
    connect(thread, &QThread::started, m, [=](){
        m->create_session(image_path ,ipv4, port);
    });
    connect(m, &session::signalResult, thread, [=](session::StFilePackage package){
        qDebug() << "收到了=====================session::signalResult信号";
        createConfirmInformationDialog(package);
    },Qt::QueuedConnection);


    connect(m, &session::signalCircle, thread, &QThread::quit);
    connect(m, &session::signalTimeout, thread, &QThread::quit);
    connect(thread, &QThread::finished, m, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    connect(m, &session::signalFailed, this, [m, this](QString path){
        qDebug() << path << "上传失败, 将会重试, ";
        this->sendImage2Server(path, m->ip(), m->port());   /** < 重新上传 */
    }, Qt::QueuedConnection);
    thread->start();
}

void CxHome::unitTestForServer()
{
    QThread *thread = new QThread(this);
    session *m = new session;
    m->set_unit_test_mode(true);
    m->moveToThread(thread);
    connect(thread, &QThread::started, m, [=](){
        m->create_session("" ,"127.0.0.1", 25565);
    });
    connect(m, &session::signalResult, thread, [=](session::StFilePackage package){
        createConfirmInformationDialog(package);
    },Qt::QueuedConnection);

    connect(thread, &QThread::finished,
            m, &QObject::deleteLater);
    connect(thread, &QThread::finished,
            thread, &QObject::deleteLater);
    connect(m, &session::signalCircle, thread, &QThread::quit);
    connect(m, &session::signalTimeout, thread, &QThread::quit);

    thread->start();
}

void CxHome::createConfirmInformationDialog(session::StFilePackage package)
{

    qDebug() << "FILE NAME ----> " << package.fileName;
#ifndef WIN32
    CxConfirmInformationDialog *dialog = new CxConfirmInformationDialog(this);
#else
    CxConfirmInformationDialog *dialog = new CxConfirmInformationDialog();
#endif
    int x = QApplication::primaryScreen()->size().width() - dialog->width();
    x /= 2;
    int y = QApplication::primaryScreen()->size().height() - dialog->height();
    y /= 2;

    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setSessionID(package.session_id);
    dialog->setRoomID(package.roomNumber);
    dialog->setKWH(package.totalEnergyKWh);
    dialog->setFilename(package.fileName);
    dialog->move(x, y);
    dialog->show();
    dialog->raise();

    QObject::connect(dialog, &CxConfirmInformationDialog::signalConfirm, this, [=](QString room_id, double kwh, CxConfirmInformationDialog *p){
        QString dst_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString dst_url = dst_path + "/temp_photo/" + QString::number(p->getSessionID()) + ".jpg";  /** < 获得图像文件的位置 */


        QString date = QDateTime::currentDateTime().toString("yyyy-MM");
        QString photo_path = dst_path + "/history/" + room_id  + "/" + date;
        QDir dir(photo_path);
        if(dir.exists())
        {
            dir.removeRecursively();
        }
        dir.mkpath(photo_path);

        QFileInfo fileinfo(dst_url);
        QFile::copy(dst_url, photo_path+"/" + fileinfo.fileName());
        qDebug() << photo_path;

        database::BillRecord m;
        strcpy(m.room_id, room_id.toLatin1().data());
        m.elec_end = kwh;
        m.created_at = p->getSessionID();
        strcpy(m.record_month, date.toLatin1().data());
        this->insert(m);
    });
}

void CxHome::threadSelfSendImage2Server(QString image_path, QString ipv4, unsigned short port)
{
    this->m_ready_session_ringbuffer.insert(std::tuple<QString, QString, unsigned short>(image_path, ipv4, port));
}

void CxHome::multiThread2SaveDatabase(database::BillRecord m)
{
    std::thread([](database::BillRecord m){
        std::vector<database::BillRecord> results;
        database::instance().search_by_room("DATA", m.room_id, results);

        bool valid = false;

        if(!results.empty())
        {
            for(auto it : results)
            {
                if(strcmp(it.record_month, m.record_month) == 0)
                {
                    it.elec_end = m.elec_end;
                    database::instance().update_full_record("DATA", it.id, it);
                    valid = true;
                    break;
                }
            }
        }

        if(!valid)
        {
            database::instance().insert_record("DATA", m);
            valid = true;
        }

    }, m).detach();
}

bool CxHome::eventFilter(QObject *object, QEvent *event)
{
    if(object->objectName() == "widget_room_information_list")
    {
        if(QEvent::Resize == event->type())
        {
            this->m_drag_main_list_widget->resize(this->ui->widget_room_information_list->size());
            if(this->m_drag_sub_list_widget)
            {
               this->m_drag_sub_list_widget->resize(this->ui->widget_room_information_list->size());
            }
        }
    }
    return false;
}

void CxHome::timerEvent(QTimerEvent *e)
{
    std::tuple<QString, QString , unsigned short> d;
    if(m_ready_session_ringbuffer.remove(d))
    {
        QString path = std::get<0>(d);
        QString ip = std::get<1>(d);
        unsigned short port = std::get<2>(d);
        this->sendImage2Server(path, ip, port);
    }

}

bool CxHome::shareMultiToWeChat(const QStringList& imgPaths)
{
#ifdef Q_OS_ANDROID
    // 1. 确保在主线程调用（Android UI 操作必须）
    if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
        QTimer::singleShot(0, this, [this, imgPaths]() {
            shareMultiToWeChat(imgPaths);
        });
        return false; // 异步调用，返回false表示已委托给主线程
    }

    // 2. 获取 Android Activity（Qt 6 标准方式）
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative",
        "activity",
        "()Landroid/app/Activity;"
        );

    if (!activity.isValid()) {
        qWarning() << "Failed to get Android Activity";
        return false;
    }

    // 3. 空列表检查
    if (imgPaths.isEmpty()) {
        qWarning() << "Image path list is empty";
        return false;
    }

    // 4. 转换 QStringList -> Java String[]
    QJniEnvironment env;
    jclass stringClass = env.findClass("java/lang/String");
    if (!stringClass) {
        qWarning() << "Failed to find String class";
        return false;
    }

    jobjectArray javaPaths = env->NewObjectArray(
        imgPaths.size(),
        stringClass,
        nullptr
        );

    if (!javaPaths) {
        qWarning() << "Failed to create String array";
        env->DeleteLocalRef(stringClass);
        return false;
    }

    for (int i = 0; i < imgPaths.size(); ++i) {
        QJniObject jstr = QJniObject::fromString(imgPaths.at(i));
        env->SetObjectArrayElement(javaPaths, i, jstr.object());
    }

    // 5. 调用 Java 方法并接收 boolean 返回值（Qt 6 风格）
    jboolean result = activity.callMethod<jboolean>(
        "shareMultiImageToWeChat",
        "([Ljava/lang/String;)Z",  // Z 表示 boolean 返回值
        javaPaths
        );

    // 6. 清理局部引用（重要！防止 JNI 引用表溢出）
    env->DeleteLocalRef(stringClass);
    env->DeleteLocalRef(javaPaths);

    qDebug() << "Initiated multi-image sharing, total:" << imgPaths.size()
             << "result:" << (result ? "success" : "failed");

    return static_cast<bool>(result);
#else
    Q_UNUSED(imgPaths);
    return false;
#endif
}
void CxHome::shareToWeChat(const QString &imgPath)
{
#ifdef Q_OS_ANDROID
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative",
        "activity",
        "()Landroid/app/Activity;"
        );

    if (!activity.isValid()) {
        qWarning() << "Failed to get Android Activity";
        return;
    }

    QJniObject jPath = QJniObject::fromString(imgPath);
    activity.callMethod<void>(
        "shareImageToWeChat",
        "(Ljava/lang/String;)V",
        jPath.object()
        );
#endif
}
void CxHome::on_pushButton_call_system_camera_clicked()
{
#ifdef Q_OS_ANDROID
#if 1
    QJniObject activity = QJniObject::callStaticObjectMethod(
        "org/qtproject/qt/android/QtNative",
        "activity",
        "()Landroid/app/Activity;"
        );

    if (!activity.isValid()) {
        qWarning() << "Failed to get Android Activity";
        return;
    }
    activity.callMethod("openCamera");
#else
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString url = path + "/temp_photo/IMG_20240121_053537.jpg";
    sendImage2Server(url, "192.168.110.238", 25565);
#endif
#else
    QFileDialog *dialog = new QFileDialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(true);
    dialog->show();

    QObject::connect(dialog, &QFileDialog::fileSelected, this, [=](QString path){
        QImage image(path);
        if(!image.isNull())
        {
            // 有效图片
            sendImage2Server(path, "127.0.0.1", 25565);

        }
    });
#endif
}

void CxHome::loadTestDialog()
{
    CxTest *t = new CxTest;
    t->setAttribute(Qt::WA_DeleteOnClose);
    t->show();
    QObject::connect(t, &CxTest::signalUnitTest, this, [=](){
        this->unitTestForServer();  /** < 启动单元测试服务，低成本测试网络通讯数据入栈的逻辑 */
    });
}

void CxHome::on_pushButton_manual_add_clicked()
{
    QDialog *dialog = new QDialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    CxDataManager *m = new CxDataManager(dialog);
    m->setAttribute(Qt::WA_DeleteOnClose);
    m->setDate(QDateTime::currentDateTime());
    QObject::connect(m, &CxDataManager::signalClose, dialog,
                         [dialog]() { dialog->close(); });

    QObject::connect(m, &CxDataManager::signalAddData, dialog,
                     [=](database::BillRecord data){
        this->insert(data);
    });

    dialog->setWindowTitle(m->windowTitle());
    dialog->setModal(true);
    dialog->show();
}


void CxHome::on_pushButton_back_clicked()
{
    if(this->m_drag_sub_list_widget)
    {
        this->m_drag_sub_list_widget->close();
        this->m_drag_sub_list_widget = nullptr;
    }

    // this->ui->pushButton_back->hide();
    // this->ui->pushButton_create_Bill->hide();
    this->m_drag_main_list_widget->show();
    // this->ui->pushButton_manual_add->show();
    // this->ui->pushButton_call_system_camera->show();
    this->ui->widget_top->hide();
    this->ui->widget_bottom->show();
    this->ui->label_title->setText("房间信息");
}


void CxHome::on_pushButton_create_Bill_clicked()
{
    if(!this->m_drag_sub_list_widget)
    {
        return;
    }


    auto list = this->m_drag_sub_list_widget->list();

    if(list.size() < 2)
    {
        QMessageBox::information(nullptr, "错误", "数据量至少要有两条、缺少数据无法计算");
        return;
    }
    auto i1 = dynamic_cast<CxUserInformattionItem *>(this->m_drag_sub_list_widget->list().at(0));
    auto i2 = dynamic_cast<CxUserInformattionItem *>(this->m_drag_sub_list_widget->list().at(1));

    double m = 0.0;

    if(i1 && i2)
    {
        auto i1_kwh = i1->getKWH() / 10.0;
        auto i2_kwh = i2->getKWH() / 10.0;
        if(i1_kwh >= i2_kwh)
        {
            m = i1_kwh - i2_kwh;
        }
        else
        {
            m = (9999.9 - i2_kwh) + i1_kwh;
        }
    }

    double f = CxIniConfigManager::instance()->getElectricityFee();
    QString date_start = QDateTime::fromSecsSinceEpoch(i2->getBillRecord().created_at).toString("yyyy-MM-dd");
    QString date_end = QDateTime::fromSecsSinceEpoch(i1->getBillRecord().created_at).toString("yyyy-MM-dd");
    QString date_current = QDateTime::currentDateTime().toString("yyyy-MM-dd");



    QString phone = CxIniConfigManager::instance()->getPhoneNumber();
    ///////此处开始生成数据
    ///
    QSize size = QApplication::primaryScreen()->size();
    QImage im = drawElectricityBillToImage(size.width(),
                                           size.height(),
                                           QString(i1->getRoomId()),
                                           "",
                                           i2->getBillRecord().elec_end/10.0,
                                           i1->getBillRecord().elec_end/10.0,
                                           m,
                                           f,
                                           m,
                                           0,
                                           m * f,
                                           date_start,
                                           date_end,
                                           date_current,
                                           phone);



    {
        QString picDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString filename = i1->getRoomId()+"_"+i1->getDate()+".png";
        im.save(picDir + "/"+ filename);
        CxConfirm2ShareDialog *d = new CxConfirm2ShareDialog;
        d->setFileName(filename);
        d->setAttribute(Qt::WA_DeleteOnClose);
        d->show();
        QObject::connect(d, &CxConfirm2ShareDialog::signalShare, this, [=](QStringList list){
            qDebug() <<"share result--->"<< this->shareMultiToWeChat(list);
        });
    }
}


void CxHome::on_pushButton_restore_factory_clicked()
{

    if(QMessageBox::information(nullptr, "警告", "您正在尝试清空所有租客数据、确认清空请选择 [yes]？",QMessageBox::Yes|QMessageBox::No) == QMessageBox::Yes)
    {

        this->m_drag_main_list_widget->clearAll();
        if(this->m_drag_sub_list_widget)
        {
            this->m_drag_sub_list_widget->clearAll();
        }
        database::instance().circle();

    }
}


void CxHome::on_pushButton_remove_current_room_data_clicked()
{

    std::vector<database::BillRecord> results;

    const char *room_id = m_current_select_room_id.toStdString().c_str();
    this->on_pushButton_back_clicked();
    database::instance().search_by_room("DATA", room_id, results);
    for(auto it : results)
    {
        database::instance().delete_record("DATA", it.id);
    }

    for(auto it : this->m_drag_main_list_widget->list())
    {
        auto p = dynamic_cast<CxUserInformattionItem *>(it);
        if(p)
        {
            if(p->getRoomId() == this->m_current_select_room_id)
            {
                this->m_drag_main_list_widget->remove(p);
                break;
            }

        }
    }
}


void CxHome::on_pushButton_setting_clicked()
{
    CxConfigSettingDialog  *d = new CxConfigSettingDialog;
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->show();
}

