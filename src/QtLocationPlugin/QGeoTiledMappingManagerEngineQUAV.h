#ifndef QGEOTILEDMAPPINGMANAGERENGINEQUAV_H
#define QGEOTILEDMAPPINGMANAGERENGINEQUAV_H

#include <QtLocation/QGeoServiceProvider>
#include <QtLocation/private/qgeotiledmap_p.h>
#include <QtLocation/private/qgeotiledmappingmanagerengine_p.h>

class QGeoTiledMapQUAV : public QGeoTiledMap
{
    Q_OBJECT
public:
    QGeoTiledMapQUAV(QGeoTiledMappingManagerEngine *engine, QObject *parent = 0);
};

class QGeoTileFetcherQUAV;

class QGeoTiledMappingManagerEngineQUAV : public QGeoTiledMappingManagerEngine
{
    Q_OBJECT
public:
    QGeoTiledMappingManagerEngineQUAV(const QVariantMap &parameters, QGeoServiceProvider::Error *error, QString *errorString);
    ~QGeoTiledMappingManagerEngineQUAV();
    QGeoMap *createMap();

private:
    void m_setCache(const QVariantMap &parameters);
};

#endif // QGEOTILEDMAPPINGMANAGERENGINEQUAV_H
