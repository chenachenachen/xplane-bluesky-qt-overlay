#include "BlueSkyCommunicator.h"
#include <QNetworkDatagram>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QDateTime>

BlueSkyCommunicator::BlueSkyCommunicator(AircraftManager *manager, QObject *parent)
    : QObject(parent), m_manager(manager)
{
    m_udpSocket = new QUdpSocket(this);

    connect(m_udpSocket, &QUdpSocket::readyRead, 
            this, &BlueSkyCommunicator::processPendingDatagrams);
}

void BlueSkyCommunicator::startListening(quint16 port) {
    if (m_udpSocket->bind(QHostAddress::Any, port)) {
        qDebug() << "BlueSkyCommunicator: SUCCESS - Listening for traffic on port" << port;
    } else {
        qDebug() << "BlueSkyCommunicator: ERROR - Failed to bind port" << port << "(Is it already used?)";
    }
}

void BlueSkyCommunicator::processPendingDatagrams() {
    while (m_udpSocket->hasPendingDatagrams()) {
        QNetworkDatagram datagram = m_udpSocket->receiveDatagram();
        QByteArray data = datagram.data();
        
        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            qDebug() << "BlueSkyCommunicator: JSON Parse Error:" << parseError.errorString();
            qDebug() << "BlueSkyCommunicator: Error at position:" << parseError.offset;
            continue;
        }
        
        if (!doc.isObject()) {
            qDebug() << "BlueSkyCommunicator: JSON is not an object!";
            continue;
        }
        
        QJsonObject root = doc.object();
        QString type = root["type"].toString();
        if (type == "aircraft_data" || type == "traffic_data") {
            QJsonArray list = root["data"].toArray();

            for (const QJsonValue &val : list) {
                if (!val.isObject()) {
                    continue;
                }
                
                QJsonObject acObj = val.toObject();
                AircraftData acData;
                
                acData.callsign = acObj["callsign"].toString();
                acData.latitude = acObj["latitude"].toDouble();
                acData.longitude = acObj["longitude"].toDouble();
                acData.altitude = acObj["altitude"].toDouble();
                acData.heading = acObj["heading"].toDouble();
                acData.speed = acObj["speed"].toDouble();
                acData.isOwnship = acObj["isOwnship"].toBool();
                acData.model = acObj["model"].toString();
                
                acData.verticalSpeed = 0.0;
                acData.pitch = 0.0;
                acData.roll = 0.0;
                acData.yaw = acData.heading;
                acData.lastUpdateMs = QDateTime::currentMSecsSinceEpoch();
                
                if (acData.isOwnship) {
                    // Ownship state is sourced directly from XPlaneConnect.
                } else {
                    m_manager->updateAircraft(acData.callsign, acData);
                }
            }
        } else {
            qDebug() << "BlueSkyCommunicator: Unknown message type:" << type;
        }
    }
}
