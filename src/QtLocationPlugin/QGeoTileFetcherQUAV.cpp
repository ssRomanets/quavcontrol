#include "QUAVMapEngine.h"
#include "QGeoTileFetcherQUAV.h"
#include "QGeoMapReplyQUAV.h"

#include <QtCore/QLocale>
#include <QtNetwork>
#include <QtLocation/private/qgeotilespec_p.h>

#include <iostream>

//-----------------------------------------------------------------------------
QGeoTileFetcherQUAV::QGeoTileFetcherQUAV(QGeoTiledMappingManagerEngine *parent)
    : QGeoTileFetcher(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
    //-- Check internet status every 30 seconds or so
    connect(&m_timer, &QTimer::timeout, this, &QGeoTileFetcherQUAV::timeout);
    m_timer.setSingleShot(true);
    m_timer.start(1000);
}

//-----------------------------------------------------------------------------
QGeoTileFetcherQUAV::~QGeoTileFetcherQUAV()
{

}

//-----------------------------------------------------------------------------
QGeoTiledMapReply* QGeoTileFetcherQUAV::getTileImage(const QGeoTileSpec& spec)
{
    std::cout<<"QGeoTiledMapReply* QGeoTileFetcherQUAV::getTileImage(const QGeoTileSpec& spec)"<<std::endl;

    //-- Build URL
    QNetworkRequest request = getQUAVMapEngine()->urlFactory()->getTileURL (spec.mapId(), spec.x(), spec.y(), spec.zoom(), m_networkManager);

    if (!request.url().isEmpty()) {
        return new QGeoTiledMapReplyQUAV(m_networkManager, request, spec);
    }
    else
    {
        std::cout<<"QGeoTiledMapReply* return nullptr;"<<std::endl;
        return nullptr;
    }
}

//-----------------------------------------------------------------------------
void QGeoTileFetcherQUAV::timeout()
{
    getQUAVMapEngine()->testInternet();
}
