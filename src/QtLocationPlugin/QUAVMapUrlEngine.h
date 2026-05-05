#ifndef QUAV_MAP_URL_ENGINE_H
#define QUAV_MAP_URL_ENGINE_H

#include "GoogleMapProvider.h"
#include "BingMapProvider.h"
#include "GenericMapProvider.h"
#include "EsriMapProvider.h"
#include "MapboxMapProvider.h"
#include "ElevationMapProvider.h"

#define MAX_MAP_ZOOM (23.0)

class UrlFactory : public QObject {
    Q_OBJECT
public:
    static const char* kCopernicusElevationProviderKey;

    UrlFactory      ();
    ~UrlFactory     ();

    QNetworkRequest getTileURL (int id, int x, int y, int zoom, QNetworkAccessManager* networkManager);

    QString getImageFormat (int id, const QByteArray& image);

    QHash<QString, MapProvider*> getProviderTable(){return m_providersTable;}

    int getIdFromType(const QString& type);
    QString getTypeFromId(int id);
    MapProvider* getMapProviderFromId(int id);

    bool isElevation(int mapId);

private:
    QHash<QString, MapProvider*> m_providersTable;
};

#endif
