
#include "BingMapProvider.h"

BingMapProvider::BingMapProvider(const QString &imageFormat, const quint32 averageSize,
                                 const QGeoMapType::MapStyle mapType, QObject* parent)
    : MapProvider(QStringLiteral("https://www.bing.com/maps/"), imageFormat, averageSize, mapType, parent) {}

static const QString RoadMapUrl = QStringLiteral("http://ecn.t%1.tiles.virtualearth.net/tiles/r%2.png?g=%3&mkt=%4");

QString BingRoadMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    Q_UNUSED(networkManager);
    const QString key = m_tileXYToQuadKey(x,y,zoom);
    return RoadMapUrl.arg(QString::number(m_getServerNum(x,y,4)), key, m_versionBingMaps, m_language);
}

static const QString SatteliteMapUrl = QStringLiteral("http://ecn.t%1.tiles.virtualearth.net/tiles/a%2.jpeg?g=%3&mkt=%4");

QString BingSatelliteMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    Q_UNUSED(networkManager);
    const QString key = m_tileXYToQuadKey(x,y,zoom);
    return SatteliteMapUrl.arg(QString::number(m_getServerNum(x,y,4)), key, m_versionBingMaps, m_language);
}

static const QString HybridMapUrl = QStringLiteral("http://ecn.t%1.tiles.virtualearth.net/tiles/h%2.jpeg?g=%3&mkt=%4");

QString BingHybridMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    Q_UNUSED(networkManager);
    const QString key = m_tileXYToQuadKey(x,y,zoom);
    return HybridMapUrl.arg(QString::number(m_getServerNum(x,y,4)), key, m_versionBingMaps, m_language);
}
