#include "QUAVApplication.h"
#include "QUAVMapEngine.h"
#include "SettingsManager.h"

#include <QByteArray>
#include <QEventLoop>
#include <QNetworkReply>
#include <QRegExp>
#include <QString>
#include <QTimer>

#include <iostream>

const char* UrlFactory::kCopernicusElevationProviderKey = "Copernicus Elevation";

UrlFactory::UrlFactory()
{
    m_providersTable["Google Street Map"] = new GoogleStreetMapProvider(this);
    m_providersTable["Google Satellite"]  = new GoogleSatelliteMapProvider(this);
    m_providersTable["Google Terrain"]    = new GoogleTerrainMapProvider(this);
    m_providersTable["Google Hybrid"]    = new GoogleHybridMapProvider(this);
    m_providersTable["Google Labels"]     = new GoogleLabelsMapProvider(this);

    m_providersTable["Bing Road"]      = new BingRoadMapProvider(this);
    m_providersTable["Bing Satellite"] = new BingSatelliteMapProvider(this);
    m_providersTable["Bing Hybrid"]    = new BingHybridMapProvider(this);

//-    m_providersTable["Statkart Topo"] = new StatkartMapProvider(this);
//-    m_providersTable["Statkart Basemap"] = new StatkartBaseMapProvider(this);

//-    m_providersTable["Eniro Topo"] = new EniroMapProvider(this);

//    // To be add later on Token entry !
//    m_providersTable["Esri World Street"] = new EsriWorldStreetMapProvider(this);
//    m_providersTable["Esri World Satellite"] = new EsriWorldSatelliteMapProvider(this);
//    m_providersTable["Esri Terrain"] = new EsriTerrainMapProvider(this);

//-    m_providersTable["Mapbox Streets"]      = new MapboxStreetMapProvider(this);
//-    m_providersTable["Mapbox Light"]        = new MapboxLightMapProvider(this);
//-    m_providersTable["Mapbox Dark"]         = new MapboxDarkMapProvider(this);
//-    m_providersTable["Mapbox Satellite"]    = new MapboxSatelliteMapProvider(this);
//-    m_providersTable["Mapbox Hybrid"]       = new MapboxHybridMapProvider(this);
//-    m_providersTable["Mapbox StreetsBasic"] = new MapboxStreetsBasicMapProvider(this);
//-    m_providersTable["Mapbox Outdoors"]     = new MapboxOutdoorsMapProvider(this);
//-    m_providersTable["Mapbox Bright"]       = new MapboxBrightMapProvider(this);
//-    m_providersTable["Mapbox Custom"]       = new MapboxCustomMapProvider(this);

//-    m_providersTable["MapQuest Map"] = new MapQuestMapMapProvider(this);
//-    m_providersTable["MapQuest Sat"] = new MapQuestSatMapProvider(this);

    m_providersTable["VWorld Street Map"] = new VWorldStreetMapProvider(this);
    m_providersTable["VWorld Satellite Map"] = new VWorldSatMapProvider(this);

//    m_providersTable[kCopernicusElevationProviderKey] = new CopernicusElevationProvider(this);

    m_providersTable["Japan-GSI Contour"] = new JapanStdMapProvider(this);
//-    m_providersTable["Japan-GSI Seamless"] = new JapanSeamlessMapProvider(this);
//-    m_providersTable["Japan-GSI Anaglyph"] = new JapanAnaglyphMapProvider(this);
//-    m_providersTable["Japan-GSI Slope"] = new JapanSlopeMapProvider(this);
//-    m_providersTable["Japan-GSI Relief"] = new JapanReliefMapProvider(this);

    m_providersTable["LINZ Basemap"] = new LINZBasemapMapProvider(this);

//-    m_providersTable["CustomURL Custom"] = new CustomURLMapProvider(this);
}

UrlFactory::~UrlFactory() {}

QString UrlFactory::getImageFormat(int id, const QByteArray& image) {
    QString type = getTypeFromId(id);
    if (m_providersTable.find(type) != m_providersTable.end()) {
        return m_providersTable[getTypeFromId(id)]->getImageFormat(image);
    } else {
        std::cout<<"getImageFormat : Map not registered : "<<type.toStdString()<<std::endl;
        return "";
    }
}

QNetworkRequest UrlFactory::getTileURL (int id, int x, int y, int zoom, QNetworkAccessManager* networkManager)
{
    QString type = getTypeFromId(id);
    if (m_providersTable.find(type) != m_providersTable.end()) {
        return m_providersTable[type]->getTileURL(x,y,zoom, networkManager);
    }
    return QNetworkRequest(QUrl());
}

QString UrlFactory::getTypeFromId(int id) {
    for (auto it = m_providersTable.constBegin(); it != m_providersTable.constEnd(); ++it) {
        if ((int)(qHash(it.key()) >> 1) == id) {
            return it.key();
        }
    }
    std::cout<<"getTypeFromId : id not found"<<id<<std::endl;
    return "";
}

MapProvider* UrlFactory::getMapProviderFromId(int id)
{
    QString type = getTypeFromId(id);
    if (!type.isEmpty()) {
        if (m_providersTable.find(type) != m_providersTable.end()) {
            return m_providersTable[type];
        }
    }
    return nullptr;
}

// Todo : qHash produce a uint bigger than max(int)
// There is still a low probability for this to
// generate similar hash for different types
int UrlFactory::getIdFromType(const QString& type)
{
    return (int)(qHash(type)>>1);
}

bool UrlFactory::isElevation(int mapId) {
    return m_providersTable[getTypeFromId(mapId)]->m_isElevationProvider();
}


