#ifndef XPLANERECEIVER_H
#define XPLANERECEIVER_H

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QHostAddress>
#include "AircraftManager.h"

/**
 * Active XPlaneConnect DataRef reader/writer.
 *
 * GETD requests retrieve ownship and camera state; DREF messages support
 * writable simulator values. The receiver binds an ephemeral reply port and
 * announces it with the XPlaneConnect CONN handshake.
 */
class XPlaneReceiver : public QObject {
    Q_OBJECT
    
public:
    explicit XPlaneReceiver(AircraftManager *manager, QObject *parent = nullptr);
    
    bool startListening(int port = 49009);
    
    void stopListening();
    
    bool isConnected() const { return m_isConnected; }

    bool setDataRef(const QString &dataref, const QVector<float> &values);
    bool setDataRefValue(const QString &dataref, float value);
    
signals:
    void connectionStatusChanged(bool connected);
    void ownshipDataReceived();
    void errorOccurred(const QString &error);
    
private slots:
    void onError(QAbstractSocket::SocketError error);
    void pollOwnship();
    
private:
    QUdpSocket *m_socket;
    QTimer *m_pollTimer;
    AircraftManager *m_manager;
    int m_xpcPort;
    QHostAddress m_xpcHost;
    bool m_isConnected;
    int m_missedPackets;
    

    bool sendGetDrefs(const QStringList &datarefs, QVector<QVector<float>> &outValues, int timeoutMs = 50);
    bool sendSetDref(const QString &dataref, const QVector<float> &values);
    QByteArray buildGetDCommand(const QStringList &datarefs) const;
    QByteArray buildDrefCommand(const QString &dataref, const QVector<float> &values) const;
    bool parseRespPacket(const QByteArray &packet, int expectedCount, QVector<QVector<float>> &outValues) const;
    void drainPendingDatagrams();
    void sendConnHandshake();
    
    struct CurrentPacket {
        double latitude;
        double longitude;
        double altitude_m;
        double heading;
        double pitch;
        double roll;
        double speed_ms;
        double verticalSpeed_ms;
        bool hasLat, hasLon, hasAlt, hasHdg, hasPitch, hasRoll, hasSpeed, hasVS;
        
        CurrentPacket() : latitude(0), longitude(0), altitude_m(0), heading(0),
                         pitch(0), roll(0), speed_ms(0), verticalSpeed_ms(0),
                         hasLat(false), hasLon(false), hasAlt(false), hasHdg(false),
                         hasPitch(false), hasRoll(false), hasSpeed(false), hasVS(false) {}
    } m_currentPacket;
};

#endif // XPLANERECEIVER_H
