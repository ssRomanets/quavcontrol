#ifndef QGEOTILEFETCHERUAV_H
#define QGEOTILEFETCHERUAV_H

#include <QtLocation/private/qgeotilefetcher_p.h>
#include <QTimer>

#include "QUAVMapUrlEngine.h"

class QGeoTiledMappingManagerEngine;
class QNetworkAccessManager;

class QGeoTileFetcherQUAV : public QGeoTileFetcher
{
    Q_OBJECT
public:
    explicit QGeoTileFetcherQUAV             (QGeoTiledMappingManagerEngine *parent = 0);
    ~QGeoTileFetcherQUAV();
public slots:
    void                    timeout         ();

private:
    QGeoTiledMapReply*      getTileImage    (const QGeoTileSpec &spec);
private:
    QNetworkAccessManager*  m_networkManager;
    QTimer                  m_timer;
};

#endif // QGEOTILEFETCHERUAV_H
