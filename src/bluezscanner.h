#pragma once

#include "scanner.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QMap>
#include <QStringList>
#include <QVariantMap>

class BluezScanner : public Scanner, public QDBusContext {
    Q_OBJECT

public:
    explicit BluezScanner(QObject *parent = nullptr);
    ~BluezScanner() override;

    void start() override;
    void stop() override;

    static bool hasSamsungManufacturerData(const QVariant &value);
    static bool hasAppleManufacturerData(const QVariant &value);

private slots:
    void interfacesAdded(const QDBusObjectPath &path, const QMap<QString, QVariantMap> &interfaces);
    void interfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces);
    void propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void loadAdapters();
    void startDiscovery();
    void readDevice(const QDBusObjectPath &path, const QVariantMap &properties);
    void fail(const QString &message);

    QDBusConnection m_bus;
    QDBusInterface *m_adapter = nullptr;
    QString m_adapterPath;
    bool m_starting = false;
    bool m_running = false;
    QMap<QString, DeviceUpdate> m_devices;
};
