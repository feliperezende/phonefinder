#pragma once

#include "scanner.h"

#include <QDateTime>
#include <QMap>
#include <QObject>
#include <QTimer>
#include <QVariantList>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(bool samsungOnly READ samsungOnly WRITE setSamsungOnly NOTIFY samsungOnlyChanged)
    Q_PROPERTY(bool appleOnly READ appleOnly WRITE setAppleOnly NOTIFY appleOnlyChanged)
    Q_PROPERTY(QString watchedId READ watchedId NOTIFY watchedIdChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)

public:
    explicit Backend(Scanner *scanner = nullptr, QObject *parent = nullptr);

    QVariantList devices() const;
    QString filter() const { return m_filter; }
    void setFilter(const QString &filter);
    bool samsungOnly() const { return m_samsungOnly; }
    void setSamsungOnly(bool enabled);
    bool appleOnly() const { return m_appleOnly; }
    void setAppleOnly(bool enabled);
    QString watchedId() const { return m_watchedId; }
    QString state() const { return m_state; }
    QString error() const { return m_error; }
    bool scanning() const { return m_state == "scanning"; }
    bool busy() const { return m_state == "starting" || m_state == "stopping"; }

    Q_INVOKABLE void startStop();
    Q_INVOKABLE void toggleWatched(const QString &id);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void setWindowActive(bool active) { m_windowActive = active; }
    void removeStaleForTest(qint64 now) { removeStale(now); }
    void addDemoDevice(const DeviceUpdate &update) { updateDevice(update); }

signals:
    void devicesChanged();
    void filterChanged();
    void samsungOnlyChanged();
    void appleOnlyChanged();
    void watchedIdChanged();
    void stateChanged();
    void errorChanged();

private:
    struct Device {
        DeviceUpdate update;
        qint64 seen = 0;
    };

    void updateDevice(const DeviceUpdate &update);
    void removeDevice(const QString &id);
    void removeStale(qint64 now);
    void setState(const QString &state);

    Scanner *m_scanner;
    QMap<QString, Device> m_devices;
    QString m_filter;
    QString m_watchedId;
    QString m_state = "idle";
    QString m_error;
    QTimer m_staleTimer;
    bool m_samsungOnly = false;
    bool m_appleOnly = false;
    bool m_windowActive = true;
};
