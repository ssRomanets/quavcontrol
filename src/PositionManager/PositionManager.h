#pragma once

#include <QGeoCoordinate>
#include <QGeoPositionInfoSource>
#include <QGeoPositionInfoSourceFactory>
#include <QJsonObject>
#include <QSerialPortInfo>

#include "SimulatedPosition.h"
#include "QUAVToolbox.h"

class QUAVPositionManager : public QUAVTool {
    Q_OBJECT

public:
    QUAVPositionManager(QUAVApplication* app, QUAVToolbox* toolbox);
    ~QUAVPositionManager();

    Q_PROPERTY(QGeoCoordinate uavsPosition READ uavsPosition NOTIFY uavsPositionChanged)

    enum QUAVPositionSource { Simulated, InternalGPS, Log, NmeaGPS};

    QGeoCoordinate uavsPosition (void) {return m_uavsPosition;}
    void           setPositionSource(QUAVPositionSource source);

    // Overrides from QGCTool
    void setToolbox(QUAVToolbox* toolbox) override;

signals:
    void uavsPositionChanged(QGeoCoordinate uavsPosition);

private:
    QGeoCoordinate m_uavsPosition;

    QGeoPositionInfoSource*     m_defaultSource     =        nullptr;
    bool                        m_usingPluginSource =        false;
    QGeoPositionInfoSource*     m_simulatedSource   =        nullptr;
};
