#include "AircraftManager.h"
#include <QStringList>
#include <QDebug>
#include <QTimer>
#include <QDateTime>


AircraftManager::AircraftManager(QObject *parent)
    : QObject(parent)
{
    m_ownship.isOwnship = true;
    m_ownship.callsign = "OWN001";

    qDebug() << "AircraftManager: Initialized";

    QTimer *gcTimer = new QTimer(this);

    connect(gcTimer, &QTimer::timeout, this, [this]() {
        removeStaleAircraft(
            QDateTime::currentMSecsSinceEpoch()
        );
    });

    gcTimer->start(500);
}


void AircraftManager::removeStaleAircraft(qint64 nowMs)
{
    constexpr qint64 staleTimeoutMs = 1000;

    QStringList staleKeys;

    for (auto it = m_aircrafts.cbegin();
         it != m_aircrafts.cend();
         ++it)
    {
        const AircraftData &aircraft = it.value();

        if (!aircraft.isOwnship &&
            nowMs - aircraft.lastUpdateMs > staleTimeoutMs)
        {
            staleKeys.append(it.key());
        }
    }

    if (staleKeys.isEmpty()) {
        return;
    }

    for (const QString &key : staleKeys) {
        qDebug() << "AircraftManager: Removed stale aircraft"
                 << key;

        m_aircrafts.remove(key);
    }

    emit aircraftUpdated("");
}

void AircraftManager::updateAircraft(const QString &callsign, const AircraftData &data) {
    if (data.isOwnship) {
        return;
    }
    
    bool isNew = !m_aircrafts.contains(callsign);
    m_aircrafts[callsign] = data;
    m_aircrafts[callsign].isOwnship = false;
    
    m_aircrafts[callsign].lastUpdateMs = QDateTime::currentMSecsSinceEpoch();
    
    if (isNew) {
        emit newAircraftAdded(callsign);
    }
    emit aircraftUpdated(callsign);
}

void AircraftManager::updateOwnshipPosition(double lat, double lon, double alt,
                                            double heading, double speed,
                                            double pitch, double roll, double vs,
                                            double viewHeading, double viewPitch,
                                            double viewRoll, double viewFov,
                                            bool hasView) {
    m_ownship.latitude = lat;
    m_ownship.longitude = lon;
    m_ownship.altitude = alt;
    m_ownship.heading = heading;
    m_ownship.speed = speed;
    m_ownship.pitch = pitch;
    m_ownship.roll = roll;
    m_ownship.verticalSpeed = vs;
    m_ownship.yaw = heading;
    if (hasView) {
        m_ownship.viewHeading = viewHeading;
        m_ownship.viewPitch = viewPitch;
        m_ownship.viewRoll = viewRoll;
        m_ownship.viewFov = viewFov;
        m_ownship.hasView = true;
    } else {
        m_ownship.hasView = false;
    }
    m_ownship.isOwnship = true;
    emit ownshipUpdated();
}
