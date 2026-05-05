#include "QUAVGeoCoordinate.h"

#include <QQmlEngine>

QUAVGeoCoordinate::QUAVGeoCoordinate(const QGeoCoordinate& coord, QObject* parent)
    : QObject       (parent)
    , m_coordinate   (coord)
    , m_dirty        (false)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

void QUAVGeoCoordinate::setCoordinate(const QGeoCoordinate& coordinate)
{
    if (m_coordinate != coordinate) {
        m_coordinate = coordinate;
        emit coordinateChanged(coordinate);
        setDirty(true);
    }
}

void QUAVGeoCoordinate::setDirty(bool dirty)
{
    if (m_dirty != dirty) {
        m_dirty = dirty;
        emit dirtyChanged(dirty);
    }
}
