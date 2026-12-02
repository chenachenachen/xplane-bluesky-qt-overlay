
#include <QtTest/QtTest>
#include <QSignalSpy>

#include "AircraftManager.h"

class AircraftManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void initialState();
    void addAircraft();
    void updateExistingAircraft();
    void ignoreOwnshipAsTraffic();
    void updateOwnshipPosition();
    void emitUpdateSignals();
    void retainAircraftAtTimeoutBoundary();
    void removeStaleAircraft();
    void removeMultipleStaleAircraft(); 
};

void AircraftManagerTest::initialState()
{
    AircraftManager manager;

    QVERIFY(manager.getAllAircraft().isEmpty());
    QVERIFY(manager.getOwnship()->isOwnship);

    QCOMPARE(manager.getOwnship()->callsign,
             QString("OWN001"));
}

void AircraftManagerTest::addAircraft()
{
    AircraftManager manager;

    AircraftData aircraft{};
    aircraft.callsign = "TFC001";
    aircraft.latitude = 49.87;
    aircraft.longitude = 8.65;
    aircraft.altitude = 5000.0;
    aircraft.heading = 90.0;
    aircraft.speed = 250.0;

    manager.updateAircraft(aircraft.callsign, aircraft);

    const auto traffic = manager.getAllAircraft();

    QCOMPARE(traffic.size(), 1);
    QVERIFY(traffic.contains("TFC001"));

    const AircraftData stored = traffic.value("TFC001");

    QCOMPARE(stored.altitude, 5000.0);
    QCOMPARE(stored.speed, 250.0);
    QCOMPARE(stored.heading, 90.0);
    QVERIFY(!stored.isOwnship);
    QVERIFY(stored.lastUpdateMs > 0);
}

void AircraftManagerTest::updateExistingAircraft()
{
    AircraftManager manager;

    AircraftData aircraft{};
    aircraft.callsign = "TFC001";
    aircraft.altitude = 5000.0;

    manager.updateAircraft(aircraft.callsign, aircraft);

    aircraft.altitude = 6000.0;

    manager.updateAircraft(aircraft.callsign, aircraft);

    const auto traffic = manager.getAllAircraft();

    QCOMPARE(traffic.size(), 1);
    QCOMPARE(traffic.value("TFC001").altitude, 6000.0);
}

void AircraftManagerTest::ignoreOwnshipAsTraffic()
{
    AircraftManager manager;

    AircraftData ownship{};
    ownship.callsign = "OWN001";
    ownship.isOwnship = true;

    manager.updateAircraft(ownship.callsign, ownship);

    QVERIFY(manager.getAllAircraft().isEmpty());
}

void AircraftManagerTest::updateOwnshipPosition()
{
    AircraftManager manager;

    manager.updateOwnshipPosition(
        49.87,
        8.65,
        10000.0,
        180.0,
        300.0
    );

    const AircraftData* ownship = manager.getOwnship();

    QCOMPARE(ownship->latitude, 49.87);
    QCOMPARE(ownship->longitude, 8.65);
    QCOMPARE(ownship->altitude, 10000.0);
    QCOMPARE(ownship->heading, 180.0);
    QCOMPARE(ownship->speed, 300.0);
    QVERIFY(ownship->isOwnship);
}

void AircraftManagerTest::emitUpdateSignals()
{
    AircraftManager manager;

    QSignalSpy newAircraftSpy(
        &manager,
        &AircraftManager::newAircraftAdded
    );

    QSignalSpy aircraftUpdatedSpy(
        &manager,
        &AircraftManager::aircraftUpdated
    );

    QSignalSpy ownshipUpdatedSpy(
        &manager,
        &AircraftManager::ownshipUpdated
    );

    QVERIFY(newAircraftSpy.isValid());
    QVERIFY(aircraftUpdatedSpy.isValid());
    QVERIFY(ownshipUpdatedSpy.isValid());

    AircraftData aircraft{};
    aircraft.callsign = "TFC001";

    manager.updateAircraft(aircraft.callsign, aircraft);

    QCOMPARE(newAircraftSpy.count(), 1);
    QCOMPARE(aircraftUpdatedSpy.count(), 1);

    QCOMPARE(
        newAircraftSpy.at(0).at(0).toString(),
        QString("TFC001")
    );

    manager.updateAircraft(aircraft.callsign, aircraft);

    QCOMPARE(newAircraftSpy.count(), 1);
    QCOMPARE(aircraftUpdatedSpy.count(), 2);

    manager.updateOwnshipPosition(
        49.87, 8.65, 10000.0, 180.0, 300.0
    );

    QCOMPARE(ownshipUpdatedSpy.count(), 1);
}


void AircraftManagerTest::retainAircraftAtTimeoutBoundary()
{
    AircraftManager manager;

    AircraftData aircraft{};
    aircraft.callsign = "TFC001";

    manager.updateAircraft(aircraft.callsign, aircraft);

    const qint64 lastUpdate =
        manager.getAllAircraft().value("TFC001").lastUpdateMs;

    QSignalSpy spy(
        &manager,
        &AircraftManager::aircraftUpdated
    );

    manager.removeStaleAircraft(lastUpdate + 999);

    QCOMPARE(manager.getAllAircraft().size(), 1);
    QCOMPARE(spy.count(), 0);

    manager.removeStaleAircraft(lastUpdate + 1000);

    QCOMPARE(manager.getAllAircraft().size(), 1);
    QCOMPARE(spy.count(), 0);
}


void AircraftManagerTest::removeStaleAircraft()
{
    AircraftManager manager;

    AircraftData aircraft{};
    aircraft.callsign = "TFC001";

    manager.updateAircraft(aircraft.callsign, aircraft);

    const qint64 lastUpdate =
        manager.getAllAircraft().value("TFC001").lastUpdateMs;

    QSignalSpy spy(
        &manager,
        &AircraftManager::aircraftUpdated
    );

    manager.removeStaleAircraft(lastUpdate + 1001);

    QVERIFY(manager.getAllAircraft().isEmpty());

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), QString());

    QVERIFY(manager.getOwnship()->isOwnship);

    // Repeated cleanup should not emit another signal.
    manager.removeStaleAircraft(lastUpdate + 2000);

    QCOMPARE(spy.count(), 1);
}


void AircraftManagerTest::removeMultipleStaleAircraft()
{
    AircraftManager manager;

    AircraftData aircraft{};

    aircraft.callsign = "TFC001";
    manager.updateAircraft(aircraft.callsign, aircraft);

    aircraft.callsign = "TFC002";
    manager.updateAircraft(aircraft.callsign, aircraft);

    aircraft.callsign = "TFC003";
    manager.updateAircraft(aircraft.callsign, aircraft);

    const auto traffic = manager.getAllAircraft();

    QCOMPARE(traffic.size(), 3);

    qint64 latestUpdate = traffic.first().lastUpdateMs;

    for (const AircraftData &entry : traffic) {
        latestUpdate = qMax(
            latestUpdate,
            entry.lastUpdateMs
        );
    }

    QSignalSpy spy(
        &manager,
        &AircraftManager::aircraftUpdated
    );

    manager.removeStaleAircraft(latestUpdate + 1001);

    QVERIFY(manager.getAllAircraft().isEmpty());

    QCOMPARE(spy.count(), 1);
}

QTEST_GUILESS_MAIN(AircraftManagerTest)

#include "test_aircraftmanager.moc"