#include "SimulatedPosition.h"

SimulatedPosition::SimulatedPosition()
    : QGeoPositionInfoSource(nullptr)
{
    // Initialize position to normal PX4 Gazebo home position
    m_lastPosition.setTimestamp(QDateTime::currentDateTime());
    m_lastPosition.setCoordinate(QGeoCoordinate(47.3977420, 8.5455941, 488));
    m_lastPosition.setAttribute(QGeoPositionInfo::Attribute::Direction, m_heading);
    m_lastPosition.setAttribute(QGeoPositionInfo::Attribute::GroundSpeed, m_horizontalVelocityMetersPerSec);
    m_lastPosition.setAttribute(QGeoPositionInfo::Attribute::VerticalSpeed, m_verticalVelocityMetersPerSec);
}

QGeoPositionInfo SimulatedPosition::lastKnownPosition(bool) const { return m_lastPosition; }

SimulatedPosition::PositioningMethods SimulatedPosition::supportedPositioningMethods() const { return AllPositioningMethods;}

void SimulatedPosition::startUpdates(void){}

void SimulatedPosition::stopUpdates(void){}

void SimulatedPosition::requestUpdate(int) {}

QGeoPositionInfoSource::Error SimulatedPosition::error() const {  return QGeoPositionInfoSource::NoError;}

