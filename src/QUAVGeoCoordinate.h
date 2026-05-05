#pragma once

#include <QObject>
#include <QGeoCoordinate>

/// This is a QGeoCoordinate within a QObject such that it can be used on a QmlObjectListModel
class QUAVGeoCoordinate : public QObject
{
    Q_OBJECT

public:
    QUAVGeoCoordinate(const QGeoCoordinate& coord, QObject* parent = nullptr);

    Q_PROPERTY(QGeoCoordinate   coordinate  READ coordinate WRITE setCoordinate NOTIFY coordinateChanged)
    Q_PROPERTY(bool             dirty       READ dirty      WRITE setDirty      NOTIFY dirtyChanged)

    QGeoCoordinate  coordinate      (void) const { return m_coordinate; }
    void            setCoordinate   (const QGeoCoordinate& coordinate);
    bool            dirty           (void) const { return m_dirty; }
    void            setDirty        (bool dirty);

signals:
    void coordinateChanged  (QGeoCoordinate coordinate);
    void dirtyChanged       (bool dirty);

private:
    QGeoCoordinate  m_coordinate;
    bool            m_dirty;
};
