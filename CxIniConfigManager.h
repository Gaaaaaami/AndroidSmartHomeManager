#ifndef CXINICONFIGMANAGER_H
#define CXINICONFIGMANAGER_H

#include <QObject>
#include <QSettings>
#include <QString>
#include <QMutex>
#include <QVariant>

class CxIniConfigManager : public QObject
{
    Q_OBJECT

public:
    // 单例模式获取实例
    static CxIniConfigManager* instance();

    // 初始化配置文件路径
    void initConfigFile(const QString& filePath);

    // 手机号读写
    void setPhoneNumber(const QString& phoneNumber);
    QString getPhoneNumber() const;

    // 电费读写
    void setElectricityFee(double fee);
    double getElectricityFee() const;

    // 通用读写
    void setValue(const QString& key, const QVariant& value);
    QVariant getValue(const QString& key, const QVariant& defaultValue = QVariant()) const;

    // 工具方法
    bool contains(const QString& key) const;
    void remove(const QString& key);
    void clear();
    void reload();
    QStringList allKeys() const;

signals:
    void configChanged(const QString& key);

private:
    // 私有构造函数
    explicit CxIniConfigManager(QObject* parent = nullptr);
    ~CxIniConfigManager();

    // 禁止拷贝
    CxIniConfigManager(const CxIniConfigManager&) = delete;
    CxIniConfigManager& operator=(const CxIniConfigManager&) = delete;

    // 辅助函数
    void ensureSettings() const;

    static CxIniConfigManager* m_instance;
    QSettings* m_settings;
    mutable QMutex m_mutex;
};

#endif // CXINICONFIGMANAGER_H