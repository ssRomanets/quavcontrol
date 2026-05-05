#ifndef QUAV_MAP_ENGINE_H
#define QUAV_MAP_ENGINE_H

#include <QString>

#include "QUAVMapUrlEngine.h"
#include "QUAVMapEngineData.h"
#include "QUAVTileCacheWorker.h"

//-----------------------------------------------------------------------------
class QUAVMapEngine : public QObject
{
    Q_OBJECT
public:
    QUAVMapEngine                ();
    ~QUAVMapEngine               ();

    void                        init                ();
    void                        addTask             (QUAVMapTask *task);
    void                        cacheTile           (const QString& type, int x, int y, int z, const QByteArray& image, const QString& format, qulonglong set = UINT64_MAX);
    void                        cacheTile           (const QString& type, const QString& hash, const QByteArray& image, const QString& format, qulonglong set = UINT64_MAX);
    QUAVFetchTileTask*          createFetchTileTask (const QString& type, int x, int y, int z);
    const QString               userAgent           () {return m_userAgent;}
    void                        setUserAgent        (const QString& ua) { m_userAgent = ua; }
    quint32                     getMaxDiskCache     ();
    quint32                     getMaxMemCache      ();
    const QString               getCachePath        () { return m_cachePath; }
    void                        testInternet        ();
    bool                        isInternetActive    () { return m_isInternetActive; }

    void                        setFullMapName      (const QString& fullMapName) {m_fullMapName = fullMapName; };
    QString                     fullMapName         ()                           {return m_fullMapName;        };

    UrlFactory*                 urlFactory          () { return m_urlFactory; }

    static QString              getTileHash         (const QString& type, int x, int y, int z);

private slots:
    void m_updateTotals          (quint32 totaltiles, quint64 totalsize, quint32 defaulttiles, quint64 defaultsize);
    void m_pruned                ();
    void m_internetStatus        (bool active);

signals:
    void updateTotals (quint32 totaltiles, quint64 totalsize, quint64 defaulttiles, quint64 defaultsize);

private:
    void m_wipeOldCaches         ();
    void m_checkWipeDirectory    (const QString& dirPath);
    bool m_wipeDirectory         (const QString& dirPath);

private:
    QUAVCacheWorker         m_worker;
    QString                 m_cachePath;
    QString                 m_cacheFile;
    UrlFactory*             m_urlFactory;
    QString                 m_userAgent;
    quint32                 m_maxDiskCache;
    quint32                 m_maxMemCache;
    bool                    m_prunning;
    bool                    m_cacheWasReset;
    bool                    m_isInternetActive;
    QString                 m_fullMapName;
};

extern QUAVMapEngine*    getQUAVMapEngine();
extern void              destroyMapEngine();

#endif // QGC_MAP_ENGINE_H
