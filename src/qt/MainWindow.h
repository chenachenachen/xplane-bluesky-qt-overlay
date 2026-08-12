#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QPushButton>
#include "AircraftManager.h"
#include "XPlaneReceiver.h"
#include "BlueSkyCommunicator.h"
#include "TrafficDisplayWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
private:
    AircraftManager *m_aircraftManager;
    XPlaneReceiver *m_xplaneReceiver;
    BlueSkyCommunicator *m_blueSkyComm;      // Receives BlueSky traffic snapshots
    TrafficDisplayWidget *m_displayWidget;
    QTimer *m_keepOnTopTimer;
    QPushButton *m_quitButton;
    
    void setupUI();
    
    void setupOverlayWindow();
    void ensureOnTop();
    
    void requestQuit();
    
    bool eventFilter(QObject *obj, QEvent *event) override;
    
protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool event(QEvent *event) override;
    
private slots:
    void onKeepOnTop();
};

#endif
