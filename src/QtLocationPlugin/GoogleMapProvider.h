#pragma once

#include "MapProvider.h"

#include <QNetworkReply>
#include <QMutex>

class GoogleMapProvider : public MapProvider {
    Q_OBJECT

public:
    GoogleMapProvider(const QString& imageFormat, const quint32 averageSize,
                      const QGeoMapType::MapStyle m_mapType, QObject* parent = nullptr);
    ~GoogleMapProvider();

// Google Specific private slots
private slots:
    void m_networkReplyError(QNetworkReply::NetworkError error);
    void m_googleVersionCompleted();
    void m_replyDestroyed();

protected:
    // Google Specific private methods
    void m_getSecGoogleWords(const int x, const int y, QString& sec1, QString& sec2) const;
    void m_tryCorrectGoogleVersions(QNetworkAccessManager* networkManager);

    // Google Specific attributes
    bool           m_googleVersionRetrieved;
    QNetworkReply* m_googleReply;
    QMutex         m_googleVersionMutex;
    QString        m_versionGoogleMap;
    QString        m_versionGoogleSatellite;
    QString        m_versionGoogleLabels;
    QString        m_versionGoogleTerrain;
    QString        m_versionGoogleHybrid;
    QString        m_secGoogleWord;
};

static const quint32 AVERAGE_GOOGLE_STREET_MAP = 4913;
static const quint32 AVERAGE_GOOGLE_SAT_MAP = 56887;
static const quint32 AVERAGE_GOOGLE_TERRAIN_MAP = 19391;

// Google Street Map

class GoogleStreetMapProvider : public GoogleMapProvider {
    Q_OBJECT

public:
    GoogleStreetMapProvider(QObject* parent = nullptr)
        : GoogleMapProvider(QStringLiteral("png"), AVERAGE_GOOGLE_STREET_MAP, QGeoMapType::StreetMap, parent) {}

protected:
     QString m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) override;
};


// Google Street Map

class GoogleSatelliteMapProvider : public GoogleMapProvider {
    Q_OBJECT

public:
    GoogleSatelliteMapProvider(QObject* parent = nullptr)
        : GoogleMapProvider(QStringLiteral("jpg"), AVERAGE_GOOGLE_SAT_MAP,
                            QGeoMapType::SatelliteMapDay, parent) {}

protected:
    QString m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) override;
};

// Google Labels Map

class GoogleLabelsMapProvider : public GoogleMapProvider {
    Q_OBJECT

public:
    GoogleLabelsMapProvider(QObject* parent = nullptr)
        : GoogleMapProvider(QStringLiteral("png"), AVERAGE_TILE_SIZE, QGeoMapType::CustomMap, parent) {}

protected:
    QString m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) override;
};

// Google Terrain Map

class GoogleTerrainMapProvider : public GoogleMapProvider {
    Q_OBJECT

public:
    GoogleTerrainMapProvider(QObject* parent = nullptr)
        : GoogleMapProvider(QStringLiteral("png"), AVERAGE_GOOGLE_TERRAIN_MAP, QGeoMapType::TerrainMap, parent) {}

protected:
    QString m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) override;
};

// Google Hybrid Map

class GoogleHybridMapProvider : public GoogleMapProvider {
    Q_OBJECT

public:
    GoogleHybridMapProvider(QObject* parent = nullptr)
        : GoogleMapProvider(QStringLiteral("png"), AVERAGE_GOOGLE_SAT_MAP, QGeoMapType::HybridMap, parent) {}

protected:
    QString m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) override;
};
