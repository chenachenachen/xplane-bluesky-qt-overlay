#ifndef AIRCRAFTMANAGER_H
#define AIRCRAFTMANAGER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QDateTime>

struct AircraftData {
    QString callsign;
    double latitude;
    double longitude;
    double altitude;   // feet
    double heading;
    double speed;      // knots
    
    // Attitude and vertical motion
    double pitch = 0.0;
    double roll = 0.0;
    double yaw = 0.0;
    double verticalSpeed = 0.0;
    
    QString model;     // e.g. "B747", "R44", "MQ9"

    bool isOwnship = false;
    
    // Camera state (ownship only)
    bool hasView = false;
    double viewHeading = 0.0;
    double viewPitch = 0.0;
    double viewRoll = 0.0;
    double viewFov = 60.0;

    // Arrival time used to remove stale traffic
    qint64 lastUpdateMs = 0;
};

class AircraftManager : public QObject {
    Q_OBJECT
    
public:
    explicit AircraftManager(QObject *parent = nullptr);
    
    QMap<QString, AircraftData> getAllAircraft() const { return m_aircrafts; }
    AircraftData* getOwnship() { return &m_ownship; }
    void updateAircraft(const QString &callsign, const AircraftData &data);
    void removeStaleAircraft(qint64 nowMs);
    void updateOwnshipPosition(double lat, double lon, double alt,
                                double heading, double speed,
                                double pitch = 0, double roll = 0, double vs = 0,
                                double viewHeading = 0, double viewPitch = 0,
                                double viewRoll = 0, double viewFov = 0,
                                bool hasView = false);
signals:
    void aircraftUpdated(const QString &callsign);
    void ownshipUpdated();
    void newAircraftAdded(const QString &callsign);
    
private:
    QMap<QString, AircraftData> m_aircrafts;
    AircraftData m_ownship;
};

#endif // AIRCRAFTMANAGER_H
