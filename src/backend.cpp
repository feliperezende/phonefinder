#include "backend.h"

#include "bluezscanner.h"

#include <algorithm>
#include <cmath>

Backend::Backend(Scanner *scanner, QObject *parent) : QObject(parent), m_scanner(scanner) {
    if (!m_scanner)
        m_scanner = new BluezScanner(this);
    else if (!m_scanner->parent())
        m_scanner->setParent(this);

    connect(m_scanner, &Scanner::started, this, [this] {
        m_error.clear();
        emit errorChanged();
        setState("scanning");
        m_staleTimer.start(1000);
    });
    connect(m_scanner, &Scanner::stopped, this, [this] {
        m_staleTimer.stop();
        setState("idle");
    });
    connect(m_scanner, &Scanner::failed, this, [this](const QString &message) {
        m_staleTimer.stop();
        m_error = message;
        emit errorChanged();
        setState("error");
    });
    connect(m_scanner, &Scanner::deviceUpdated, this, &Backend::updateDevice);
    connect(m_scanner, &Scanner::deviceRemoved, this, &Backend::removeDevice);
    connect(&m_staleTimer, &QTimer::timeout, this, [this] {
        if (m_windowActive)
            removeStale(QDateTime::currentMSecsSinceEpoch());
    });
}

QVariantList Backend::devices() const {
    QVector<const Device *> sorted;
    sorted.reserve(m_devices.size());
    for (auto it = m_devices.cbegin(); it != m_devices.cend(); ++it)
        sorted.append(&it.value());
    std::sort(sorted.begin(), sorted.end(), [](const Device *a, const Device *b) {
        return a->update.rssi > b->update.rssi;
    });

    QVariantList result;
    for (const Device *device : sorted) {
        const auto &update = device->update;
        if (!m_watchedId.isEmpty() && update.id != m_watchedId)
            continue;
        if ((m_samsungOnly || m_appleOnly)
            && !((m_samsungOnly && update.samsung) || (m_appleOnly && update.apple)))
            continue;
        if (!m_filter.isEmpty() && !update.name.contains(m_filter, Qt::CaseInsensitive)
            && !update.address.contains(m_filter, Qt::CaseInsensitive)
            && !(update.samsung && m_filter.compare("samsung", Qt::CaseInsensitive) == 0)
            && !(update.apple && m_filter.compare("apple", Qt::CaseInsensitive) == 0))
            continue;
        const int strength = std::clamp(static_cast<int>(std::round((update.rssi + 100) * 100.0 / 70.0)), 0, 100);
        QVariantMap row;
        row.insert("id", update.id);
        row.insert("name", update.name);
        row.insert("address", update.address);
        row.insert("rssi", update.rssi);
        row.insert("strength", strength);
        row.insert("samsung", update.samsung);
        row.insert("apple", update.apple);
        result.append(row);
        if (result.size() == 20)
            break;
    }
    return result;
}

void Backend::setFilter(const QString &filter) {
    const QString clean = filter.trimmed();
    if (m_filter == clean)
        return;
    m_filter = clean;
    emit filterChanged();
    emit devicesChanged();
}

void Backend::setSamsungOnly(bool enabled) {
    if (m_samsungOnly == enabled)
        return;
    m_samsungOnly = enabled;
    emit samsungOnlyChanged();
    emit devicesChanged();
}

void Backend::setAppleOnly(bool enabled) {
    if (m_appleOnly == enabled)
        return;
    m_appleOnly = enabled;
    emit appleOnlyChanged();
    emit devicesChanged();
}

void Backend::startStop() {
    if (busy())
        return;
    if (scanning()) {
        setState("stopping");
        m_scanner->stop();
    } else {
        m_error.clear();
        emit errorChanged();
        setState("starting");
        m_scanner->start();
    }
}

void Backend::toggleWatched(const QString &id) {
    m_watchedId = m_watchedId == id ? QString() : id;
    emit watchedIdChanged();
    emit devicesChanged();
}

void Backend::clearSelection() {
    if (!m_watchedId.isEmpty()) {
        m_watchedId.clear();
        emit watchedIdChanged();
    }
    if (!m_filter.isEmpty())
        setFilter(QString());
    if (m_samsungOnly)
        setSamsungOnly(false);
    if (m_appleOnly)
        setAppleOnly(false);
    emit devicesChanged();
}

void Backend::updateDevice(const DeviceUpdate &update) {
    m_devices.insert(update.id, Device{update, QDateTime::currentMSecsSinceEpoch()});
    emit devicesChanged();
}

void Backend::removeDevice(const QString &id) {
    if (m_devices.remove(id) == 0)
        return;
    if (m_watchedId == id) {
        m_watchedId.clear();
        emit watchedIdChanged();
    }
    emit devicesChanged();
}

void Backend::removeStale(qint64 now) {
    bool changed = false;
    for (auto it = m_devices.begin(); it != m_devices.end();) {
        if (now - it->seen <= 8000) {
            ++it;
            continue;
        }
        if (m_watchedId == it->update.id) {
            m_watchedId.clear();
            emit watchedIdChanged();
        }
        it = m_devices.erase(it);
        changed = true;
    }
    if (changed)
        emit devicesChanged();
}

void Backend::setState(const QString &state) {
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}
