#pragma once

#include <QtPositioning/qgeopositioninfosource.h>

#include <QTimer>
#include <QDateTime>
#include <QGeoCoordinate>
#include <QGeoPositionInfo>
#include <QGeoPositionInfoSource>

class SimulatedPosition : public QGeoPositionInfoSource
{
    Q_OBJECT

public:
    SimulatedPosition();

    QGeoPositionInfo lastKnownPosition(bool fromSatellitePositioningMethodsOnly = false) const override;

    PositioningMethods supportedPositioningMethods (void) const override;
    int                minimumUpdateInterval       (void) const override {return m_updateIntervalMsecs;}
    Error              error                       (void) const override;

public slots:
    void startUpdates (void) override;
    void stopUpdates  (void) override;
    void requestUpdate (int timeout = 5000) override;

private:
    QGeoPositionInfo m_lastPosition;

    static constexpr int    m_updateIntervalMsecs            = 1000;
    static constexpr double m_horizontalVelocityMetersPerSec = 0.5;
    static constexpr double m_verticalVelocityMetersPerSec   = 0.1;
    static constexpr double m_heading                        = 45;
};



