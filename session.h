#ifndef SMART_SESSION_H
#define SMART_SESSION_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QTcpSocket>
#include <QDebug>
#include <mutex>

class session : public QObject{

    Q_OBJECT
public:
    enum enuSessionCommand {
        SESSION_NONE,
        SESSION_CREATE,
        SESSUIB_ACK,
        SESSION_PACKAGE,
        SESSION_CLOSE,
        SESSION_UNIT_TEST
    };

    typedef struct {
        enuSessionCommand mode;
        unsigned long long session_id;
        int package_id;
        int ack_id;
        int package_index;
        int package_length;
        int package_total_size;
        char append[16];
        char fileName[64];
        double totalEnergyKWh;
        char roomNumber[32];
    } StFilePackage;

public:
    session();
    virtual ~session();
public:
    QString ip();
    unsigned short port();
public:
    void create_session(QString path, QString ipv4, quint16 port);
    void set_unit_test_mode(bool real);
signals:
    void signalTimeout();
    void signalCircle();
    void signalFailed(QString);
    void signalResult(StFilePackage );
private:
     bool initialize_session(QTcpSocket *socket, unsigned long long session_id);
     bool send_file2server(QTcpSocket *socket,
                                 QString path,
                                 unsigned long long session_id,
                                 int once_send_size = 1024);
private:
    std::mutex m_mutex;
    QTcpSocket *m_socket = nullptr;
    bool m_unit_test = false;

    QString m_ip;
    unsigned short m_port;

};
#endif //SMART_SESSION_H