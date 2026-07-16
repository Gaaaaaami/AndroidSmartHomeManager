#include "cxiniconfigmanager.h"
#include <QCoreApplication>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QFileInfo>

// 静态成员初始化
CxIniConfigManager* CxIniConfigManager::m_instance = nullptr;

CxIniConfigManager::CxIniConfigManager(QObject* parent)
    : QObject(parent), m_settings(nullptr)
{
    // 默认使用应用程序目录下的 config.ini

    QString write_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString defaultPath = write_path + "/config.ini";
    m_settings = new QSettings(defaultPath, QSettings::IniFormat, this);


    QFileInfo fileInfo(defaultPath);
    bool fileExists = fileInfo.exists();
    // 如果文件不存在，设置默认值
    if (!fileExists) {
        // 设置默认值：电费为7.0，手机号为空
        m_settings->setValue("Billing/ElectricityFee", 7.0);
        m_settings->setValue("UserInfo/PhoneNumber", "");
        m_settings->sync(); // 立即写入文件
    }

}

CxIniConfigManager::~CxIniConfigManager()
{
    if (m_settings) {
        m_settings->sync();
    }
}

CxIniConfigManager* CxIniConfigManager::instance()
{
    static QMutex mutex;
    QMutexLocker locker(&mutex);
    if (!m_instance) {
        m_instance = new CxIniConfigManager();
    }
    return m_instance;
}

void CxIniConfigManager::initConfigFile(const QString& filePath)
{
    QMutexLocker locker(&m_mutex);
    if (m_settings) {
        delete m_settings;
    }
    m_settings = new QSettings(filePath, QSettings::IniFormat, this);
}

void CxIniConfigManager::ensureSettings() const
{
    if (!m_settings) {
        const_cast<CxIniConfigManager*>(this)->m_settings =
            new QSettings(QCoreApplication::applicationDirPath() + "/config.ini",
                          QSettings::IniFormat,
                          const_cast<CxIniConfigManager*>(this));
    }
}

// ==================== 手机号 ====================
void CxIniConfigManager::setPhoneNumber(const QString& phoneNumber)
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->setValue("UserInfo/PhoneNumber", phoneNumber);
    m_settings->sync();
    emit configChanged("UserInfo/PhoneNumber");
}

QString CxIniConfigManager::getPhoneNumber() const
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    return m_settings->value("UserInfo/PhoneNumber", "").toString();
}

// ==================== 电费 ====================
void CxIniConfigManager::setElectricityFee(double fee)
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->setValue("Billing/ElectricityFee", fee);
    m_settings->sync();
    emit configChanged("Billing/ElectricityFee");
}

double CxIniConfigManager::getElectricityFee() const
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    return m_settings->value("Billing/ElectricityFee", 0.0).toDouble();
}

// ==================== 通用接口 ====================
void CxIniConfigManager::setValue(const QString& key, const QVariant& value)
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->setValue(key, value);
    m_settings->sync();
    emit configChanged(key);
}

QVariant CxIniConfigManager::getValue(const QString& key, const QVariant& defaultValue) const
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    return m_settings->value(key, defaultValue);
}

bool CxIniConfigManager::contains(const QString& key) const
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    return m_settings->contains(key);
}

void CxIniConfigManager::remove(const QString& key)
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->remove(key);
    m_settings->sync();
}

void CxIniConfigManager::clear()
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->clear();
    m_settings->sync();
}

void CxIniConfigManager::reload()
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    m_settings->sync();
}

QStringList CxIniConfigManager::allKeys() const
{
    QMutexLocker locker(&m_mutex);
    ensureSettings();
    return m_settings->allKeys();
}