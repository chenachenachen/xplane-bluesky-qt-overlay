#ifndef TRAFFICDISPLAYWIDGET_H
#define TRAFFICDISPLAYWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QUdpSocket>
#include "AircraftManager.h"

// Display modes used in the visualization study.
enum InterfaceMode {
    MODE_HIDDEN = 1,     // Baseline without overlay cues
    MODE_NO_TUNNEL = 2,  // Target symbols and labels only
    MODE_GLOW = 3,       // Glow/core predictive tunnel
    MODE_RIBBED = 4      // Ribbed predictive tunnel
};

class TrafficDisplayWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrafficDisplayWidget(AircraftManager *manager, QWidget *parent = nullptr);
    ~TrafficDisplayWidget() = default;

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;

private slots:
    void onRefreshTimer();
    void onAircraftUpdated(const QString &id);
    void onOwnshipUpdated();
    void takeBurstScreenshots();
    
    void onCommandReceived();

private:
    AircraftManager *m_manager;
    QTimer *m_refreshTimer;
    
    QUdpSocket *m_cmdSocket;
    InterfaceMode m_currentMode;
};

#endif // TRAFFICDISPLAYWIDGET_H
