#include "bluezscanner.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QTimer>

namespace {
using InterfaceMap = QMap<QString, QVariantMap>;
using ManagedObjects = QMap<QDBusObjectPath, InterfaceMap>;

void registerBluezTypes() {
    static bool registered = false;
    if (registered)
        return;
    qDBusRegisterMetaType<InterfaceMap>();
    qDBusRegisterMetaType<ManagedObjects>();
    registered = true;
}
} // namespace

BluezScanner::BluezScanner(QObject *parent)
    : Scanner(parent), m_bus(QDBusConnection::systemBus()) {
    registerBluezTypes();
    if (!m_bus.isConnected()) {
        QTimer::singleShot(0, this, [this] { fail(tr("Cannot connect to the system Bluetooth service.")); });
        return;
    }
    m_bus.connect("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "InterfacesAdded", this,
                  SLOT(interfacesAdded(QDBusObjectPath,QMap<QString,QVariantMap>)));
    m_bus.connect("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "InterfacesRemoved", this,
                  SLOT(interfacesRemoved(QDBusObjectPath,QStringList)));
    m_bus.connect("org.bluez", QString(), "org.freedesktop.DBus.Properties", "PropertiesChanged", this,
                  SLOT(propertiesChanged(QString,QVariantMap,QStringList)));
}

BluezScanner::~BluezScanner() {
    if (m_adapter && m_running)
        m_adapter->asyncCall("StopDiscovery");
}

void BluezScanner::start() {
    if (m_starting || m_running)
        return;
    if (!m_bus.isConnected()) {
        fail(tr("Cannot connect to the system Bluetooth service."));
        return;
    }
    m_starting = true;
    loadAdapters();
}

void BluezScanner::stop() {
    m_starting = false;
    if (!m_adapter || !m_running) {
        emit stopped();
        return;
    }
    m_running = false;
    auto *watcher = new QDBusPendingCallWatcher(m_adapter->asyncCall("StopDiscovery"), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *reply) {
        reply->deleteLater();
        if (reply->isError())
            emit failed(reply->error().message());
        emit stopped();
    });
}

void BluezScanner::loadAdapters() {
    QDBusInterface objects("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", m_bus, this);
    auto *watcher = new QDBusPendingCallWatcher(objects.asyncCall("GetManagedObjects"), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *reply) {
        reply->deleteLater();
        if (!m_starting)
            return;
        if (reply->isError()) {
            fail(reply->error().message());
            return;
        }
        const QDBusPendingReply<ManagedObjects> objects = *reply;
        const ManagedObjects managed = objects.value();
        for (auto it = managed.cbegin(); it != managed.cend(); ++it) {
            const auto interfaces = it.value();
            if (m_adapterPath.isEmpty() && interfaces.contains("org.bluez.Adapter1")) {
                const QVariantMap adapter = interfaces.value("org.bluez.Adapter1");
                if (!adapter.value("Powered").toBool()) {
                    fail(tr("Bluetooth is off. Turn it on in Linux Settings, then try again."));
                    return;
                }
                m_adapterPath = it.key().path();
            }
            if (interfaces.contains("org.bluez.Device1"))
                readDevice(it.key(), interfaces.value("org.bluez.Device1"));
        }
        if (m_adapterPath.isEmpty()) {
            fail(tr("No Bluetooth adapter was found."));
            return;
        }
        m_adapter = new QDBusInterface("org.bluez", m_adapterPath, "org.bluez.Adapter1", m_bus, this);
        QVariantMap filter;
        filter.insert("Transport", "le");
        filter.insert("DuplicateData", true);
        auto *filtered = new QDBusPendingCallWatcher(m_adapter->asyncCall("SetDiscoveryFilter", filter), this);
        connect(filtered, &QDBusPendingCallWatcher::finished, this,
                [this](QDBusPendingCallWatcher *filterReply) {
                    filterReply->deleteLater();
                    if (!m_starting)
                        return;
                    if (filterReply->isError()) {
                        fail(filterReply->error().message());
                        return;
                    }
                    startDiscovery();
                });
    });
}

void BluezScanner::startDiscovery() {
    auto *watcher = new QDBusPendingCallWatcher(m_adapter->asyncCall("StartDiscovery"), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *reply) {
        reply->deleteLater();
        if (!m_starting)
            return;
        if (reply->isError()) {
            fail(reply->error().message());
            return;
        }
        m_starting = false;
        m_running = true;
        emit started();
    });
}

bool BluezScanner::hasSamsungManufacturerData(const QVariant &value) {
    constexpr quint16 samsungCompanyId = 0x0075;
    return qdbus_cast<QMap<quint16, QByteArray>>(value).contains(samsungCompanyId);
}

bool BluezScanner::hasAppleManufacturerData(const QVariant &value) {
    constexpr quint16 appleCompanyId = 0x004c;
    return qdbus_cast<QMap<quint16, QByteArray>>(value).contains(appleCompanyId);
}

void BluezScanner::readDevice(const QDBusObjectPath &path, const QVariantMap &properties) {
    DeviceUpdate device = m_devices.value(path.path());
    device.id = path.path();
    device.address = properties.value("Address", device.address).toString();
    device.name = properties.value("Name", properties.value("Alias", device.name)).toString();
    if (device.name.isEmpty())
        device.name = tr("Unnamed device");
    device.rssi = properties.value("RSSI", device.rssi).toInt();
    const QVariant manufacturerData = properties.value("ManufacturerData");
    if (manufacturerData.isValid()) {
        device.samsung = hasSamsungManufacturerData(manufacturerData);
        device.apple = hasAppleManufacturerData(manufacturerData);
    }
    m_devices.insert(device.id, device);
    emit deviceUpdated(device);
}

void BluezScanner::interfacesAdded(const QDBusObjectPath &path, const QMap<QString, QVariantMap> &interfaces) {
    if (interfaces.contains("org.bluez.Device1"))
        readDevice(path, interfaces.value("org.bluez.Device1"));
}

void BluezScanner::interfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces) {
    if (!interfaces.contains("org.bluez.Device1"))
        return;
    m_devices.remove(path.path());
    emit deviceRemoved(path.path());
}

void BluezScanner::propertiesChanged(const QString &interface, const QVariantMap &changed,
                                     const QStringList &invalidated) {
    Q_UNUSED(invalidated)
    if (interface != "org.bluez.Device1")
        return;
    // QDBusContext supplies the device object path omitted from the signal arguments.
    readDevice(QDBusObjectPath(message().path()), changed);
}

void BluezScanner::fail(const QString &message) {
    m_starting = false;
    m_running = false;
    emit failed(message);
}
