#ifndef CXHOME_H
#define CXHOME_H

#include <QWidget>
#include <QShortcut>
#include <QDialog>
#include <QScroller>
#include <QScrollerProperties>
#include <QEvent>
#include <QDateTime>
#include <QMessageBox>
#include <tuple>
#include "session.h"
#include "database.h"
#include "CxTest.h"
#include "session.h"
#include "CxDataManager.h"
#include "CxDragListWidget.h"

#include "ringbuffer.hpp"
QT_BEGIN_NAMESPACE
namespace Ui {
class CxHome;
}
QT_END_NAMESPACE

class CxHome : public QWidget
{
    Q_OBJECT

public:
    explicit CxHome(QWidget *parent = nullptr);
    ~CxHome() override;
public:
    void initialize();
    void insert(const database::BillRecord &m, bool write_to_database = true);
    void sendImage2Server(QString image_path, QString ipv4, unsigned short port);
    void createConfirmInformationDialog(session::StFilePackage);
    void threadSelfSendImage2Server(QString image_path, QString ipv4, unsigned short port);
    void shareToWeChat(const QString &imgPath);
    bool shareMultiToWeChat(const QStringList& imgPaths);
public:
    QImage drawElectricityBillToImage(
        int width = 800,
        int height = 600,

        // 基本信息
        const QString& roomNumber = "301",
        const QString& meterNumber = "DG-301",

        // 读数明细
        double previousReading = 12345.0,
        double currentReading = 12618.0,
        double electricityUsed = 273.0,
        double unitPrice = 0.699,

        // 费用明细
        double electricityFee = 190.83,
        double sharedFee = 12.00,
        double totalFee = 190.83,

        // 账期信息
        const QString& periodStart = "2026.06.01",
        const QString& periodEnd = "2026.06.30",
        const QString& dueDate = "2026.07.05",
        const QString& landlordPhone = "138****8888"
            );
public: //DEBUG
    void unitTestForServer();
private:
    void multiThread2SaveDatabase(database::BillRecord m);
protected:
    virtual bool eventFilter(QObject *object, QEvent *event) override;
    virtual void timerEvent(QTimerEvent *e) override;
private slots:
    void on_pushButton_call_system_camera_clicked();
    void on_pushButton_manual_add_clicked();
    void on_pushButton_back_clicked();
    void on_pushButton_create_Bill_clicked();
    void on_pushButton_restore_factory_clicked();
    void on_pushButton_remove_current_room_data_clicked();
    void on_pushButton_setting_clicked();

private:
    void loadTestDialog();
private:
    Ui::CxHome *ui;
    CxDragListWidget *m_drag_main_list_widget = nullptr;
    CxDragListWidget *m_drag_sub_list_widget = nullptr;
private:
    QString m_current_select_room_id = "";
    Ringbuffer<std::tuple<QString, QString , unsigned short>> m_ready_session_ringbuffer;
};
#endif // CXHOME_H
