#include "CxHome.h"
#include "CxTest.h"
#include "CxDragListWidget.h"
#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include "uv_tangent_demo.h"

CxHome *m_home = nullptr;
#ifdef Q_OS_ANDROID

void moveFile2DstSrc(QString src);

extern "C" JNIEXPORT void JNICALL
Java_org_androidsmarthomemanager_src_Home_notifyQtPhotoReady(JNIEnv* env, jobject, jstring java_path)
{
    const char *path = env->GetStringUTFChars(java_path, nullptr);
    QString qt_path = QString::fromUtf8(path);
    env->ReleaseStringUTFChars(java_path, path);
    {
        ::m_home->threadSelfSendImage2Server(qt_path, "192.168.110.238", 25565);
    }
}
#endif
// void moveFile2DstSrc(QString src)
// {
//     QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
//     QFileInfo file(src);
//     if(file.exists())
//     {
//         QString dst_path = path+"/temp_photo/" + file.fileName();
//         qDebug() << QFile::copy(src, dst_path);
//     }
// }

static void initializePhotoDir()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString url = path + "/temp_photo";
    QDir dir(url);
    if(!dir.exists())
    {
        dir.mkdir(url);
    }

    url = path + "/history";
    dir.setPath(url);

    if(!dir.exists())
    {
        dir.mkdir(url);
    }
}

static void initialize()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    qDebug() << __FUNCTION__ << path;
#ifdef WIN32
    QDir dir(path);
    if(!dir.exists())
    {
        dir.mkdir(path);
    }
    path = ".";
#endif
    QString name = "SmartHomeManangerDB.db";
    QString url = path + "/" + name;
    database::instance().initialize_table(url.toUtf8().data());
    database::instance().create_table("DATA");
    initializePhotoDir();
}

int main(int argc, char *argv[])
{

    QApplication a(argc, argv);
    initialize(); /** < 初始化数据库 */
    m_home = new CxHome;
    m_home->setAttribute(Qt::WA_DeleteOnClose);
    m_home->show();
    m_home->setFocusPolicy(Qt::StrongFocus);


    return QCoreApplication::exec();
}
