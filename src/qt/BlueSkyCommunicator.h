#ifndef BLUESKYCOMMUNICATOR_H
#define BLUESKYCOMMUNICATOR_H

#include <QObject>
#include <QUdpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "AircraftManager.h"

class BlueSkyCommunicator : public QObject {
    Q_OBJECT
public:
    explicit BlueSkyCommunicator(AircraftManager *manager, QObject *parent = nullptr);
    
    // Listen for batched JSON traffic snapshots from the Python bridge.
    void startListening(quint16 port = 49004);

private slots:
    void processPendingDatagrams();

private:
    QUdpSocket *m_udpSocket;
    AircraftManager *m_manager;
};

#endif // BLUESKYCOMMUNICATOR_H
