#pragma once

#include <QObject>
#include <QString>

struct DeviceUpdate {
    QString id;
    QString name;
    QString address;
    int rssi = -100;
    bool samsung = false;
    bool apple = false;
};

// The backend uses this small interface so tests can supply advertisements
// without touching the computer's real Bluetooth adapter.
class Scanner : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    virtual void start() = 0;
    virtual void stop() = 0;

signals:
    void started();
    void stopped();
    void failed(const QString &message);
    void deviceUpdated(const DeviceUpdate &device);
    void deviceRemoved(const QString &id);
};
