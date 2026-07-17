#include "session.h"
#include "database.h"

#include <QFile>
#include <QByteArray>
#include <QTimer>
#include <QEventLoop>
#include <QThread>

#include <QDateTime>
#include <QStandardPaths>

// extern void notifyUI(const char* msg);
// extern void notifyHasNewRoomJoin(const char *msg);

static bool readFile(QString path, QByteArray &buffer)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "file open failed:" << path;
        return false;
    }

    buffer = f.readAll();
    qInfo() << "file size ================================>" << buffer.size() << "bytes";
    return true;
}

session::session() {}
session::~session()
{
    m_mutex.lock();
    qDebug() << this << ">>>>>>>>[circle]" << __FUNCTION__;
    if(this->m_socket)
    {
        this->m_socket->deleteLater();
    }
    m_mutex.unlock();

}

QString session::ip()
{
    return this->m_ip;
}

unsigned short session::port()
{
    return this->m_port;
}

bool session::initialize_session(QTcpSocket *socket, unsigned long long session_id)
{
    StFilePackage pkg{};
    pkg.mode = SESSION_CREATE;
    pkg.session_id = session_id;
    strcpy(pkg.append, "");

    QByteArray data;
    data.resize(1024);
    memcpy(data.data(), &pkg, sizeof(pkg));


    socket->write(data);
    socket->flush();

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    bool ok = false;

    QObject::connect(socket, &QTcpSocket::readyRead, [&,socket]() {
        if (socket->bytesAvailable() >= sizeof(StFilePackage)) {
            StFilePackage resp;
            QByteArray buffer = socket->readAll();
            memcpy(&resp, buffer.data(), sizeof(resp));


            if (resp.session_id == session_id &&
                resp.mode == SESSUIB_ACK &&
                strcmp(resp.append, "OK") == 0) {
                qInfo() << "握手成功 | session id:" << resp.session_id;
                ok = true;
                loop.quit();

                socket->disconnect();
            }
        }
    });

    QObject::connect(&timeout, &QTimer::timeout, [&]() {
        qWarning() << "等待服务器响应超时（5秒）";
        loop.quit();
    });

    timeout.start(5000);
    loop.exec();
    return ok;
}

void session::create_session(QString path, QString ipv4, quint16 port)
{

    this->m_ip = ipv4;
    this->m_port = port;

    unsigned long long session_id =
        QDateTime::currentMSecsSinceEpoch();

    qInfo() << "=========================";
    qInfo() << "文件:" << path;
    qInfo() << "IP:" << ipv4 << ":" << port;
    qInfo() << "SessionID:" << session_id;

    QTcpSocket *sock = new QTcpSocket();
    this->m_socket = sock;
    sock->connectToHost(ipv4, port);

    if (!sock->waitForConnected(5000)) {
        qWarning() << "连接失败 >>>>> " << sock->errorString();
        emit this->signalFailed(path);
        emit this->signalCircle();
        return;
    }

    if (!initialize_session(sock, session_id)) {
        qWarning() << "服务器无响应，请联系工程师";
        sock->disconnectFromHost();
        emit this->signalFailed(path);
        emit this->signalCircle();
        return;
    }

    if (!m_unit_test && send_file2server(sock, path, session_id, 512)) {
        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);

        QObject::connect(sock, &QTcpSocket::readyRead, [&]() {
            if (sock->bytesAvailable() >= sizeof(StFilePackage)) {
                StFilePackage pkg;

                QByteArray buffer = sock->readAll();
                memcpy(&pkg, buffer.data(), sizeof(pkg));

                if (pkg.mode == SESSUIB_ACK &&
                    pkg.session_id == session_id &&
                    strcmp(pkg.append, "OCR-RESULT") == 0) {

                    qInfo() << "收到 OCR 结果";

                                            char msg[2048]{};
                        sprintf(msg, "房间号:%s\n用电情况:%d\\KWH",
                        pkg.roomNumber, int(pkg.totalEnergyKWh));
                        emit this->signalResult(pkg);
                        emit this->signalCircle();
                        timeout.stop();



                    loop.quit();
                }
            }
        });

        timeout.start(30000);
        QObject::connect(&timeout, &QTimer::timeout, &loop, [=](){
            qDebug() << session_id << "会话超时了。";
            emit this->signalFailed(path);
            emit this->signalTimeout();
            emit this->signalCircle();
        });
        loop.exec();
    }
    else
    {
        // 单元测试模式
        QEventLoop loop;

        StFilePackage pkg{};
        pkg.mode = SESSION_UNIT_TEST;
        pkg.session_id = session_id;
        pkg.package_index = 0;
        pkg.package_length = 0;
        pkg.package_total_size = 0;

        QByteArray buffer;
        buffer.resize(1024);
        memcpy(buffer.data(), &pkg, sizeof(pkg));
        sock->write(buffer);

        QObject::connect(sock, &QTcpSocket::readyRead, [&]() {
            if (sock->bytesAvailable() >= sizeof(StFilePackage))
            {
                StFilePackage pkg;
                QByteArray buffer = sock->readAll();
                memcpy(&pkg, buffer.data(), sizeof(pkg));

                if(SESSION_UNIT_TEST == pkg.mode && pkg.session_id == session_id)
                {
                    // 单元测试消息

                    if(strcmp(pkg.append, "OCR-RESULT") == 0)
                    {
                        emit this->signalResult(pkg);
                        emit this->signalCircle();
                        loop.quit();    /** < 确认接收到了单元测试消息、触发loop结束  */
                    }
                }
            }
        });

        loop.exec();
    }

    m_mutex.lock();
    this->m_socket = nullptr;
    sock->disconnectFromHost();
    sock->deleteLater();
    m_mutex.unlock();
}

void session::set_unit_test_mode(bool real)
{
    // 启动与服务器之间的单元测试模式
    this->m_unit_test = real;
}

bool session::send_file2server(QTcpSocket *sock,
                               QString path,
                               unsigned long long session_id,
                               int once_send_size)
{
    QByteArray fileBuf;
    if (!readFile(path, fileBuf)) {
        qWarning() << "文件加载失败";
        return false;
    }
    
    {
        QString dst_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString dst_url = dst_path + "/temp_photo/" + QString::number(session_id) + ".jpg";
        qDebug() << "重写入------------>" << QFile::copy(path, dst_url);
    }

    int totalSize = fileBuf.size();
    int count = (totalSize + once_send_size - 1) / once_send_size;
    unsigned long long sent = 0;

    for (int idx = 0; idx < count; ++idx) {
        int size = once_send_size;
        if (idx == count - 1)
            size = totalSize % once_send_size;

        StFilePackage pkg{};
        pkg.mode = SESSION_PACKAGE;
        pkg.session_id = session_id;
        pkg.package_index = idx;
        pkg.package_length = size;
        pkg.package_total_size = totalSize;

        QByteArray block;
        block.resize(1024);
        memcpy(block.data(), &pkg, sizeof(pkg));
        memcpy(block.data() + sizeof(pkg),
               fileBuf.constData() + idx * once_send_size,
               size);

        if (sock->write(block) <= 0) {
            qWarning() << "发送失败 | index:" << idx;
            return false;
        }

        sent += size;
        int prog = int(sent * 100.0 / totalSize);
        char msg[128]{};
        sprintf(msg, "%d %%", prog);
    }

    qInfo() << "会话传输完成 | session:" << session_id
            << "| bytes:" << sent;
    return true;
}