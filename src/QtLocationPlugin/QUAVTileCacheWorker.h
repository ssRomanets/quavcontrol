#ifndef QUAV_TILE_CACHE_WORKER_H
#define QUAV_TILE_CACHE_WORKER_H

#include <QString>
#include <QHostInfo>
#include <QThread>
#include <QDateTime>
#include <QFile>
#include <QQueue>
#include <QMutex>
#include <QMutexLocker>
#include <QWaitCondition>
#include <QtNetwork/QHostInfo>
#include <QScopedPointer>
#include <QtNetwork/QTcpSocket>
#include <QSettings>
#include <QtNetwork/QNetworkProxy>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>

class QUAVMapTask;
class QUAVCachedTileSet;

//-----------------------------------------------------------------------------
class QUAVCacheWorker : public QThread
{
    Q_OBJECT
public:
    QUAVCacheWorker  ();
    ~QUAVCacheWorker ();

    void    quit            ();
    bool    enqueueTask     (QUAVMapTask* task);
    void    setDatabaseFile (const QString& path);

protected:
    void    run             ();

private slots:
    void        m_lookupReady            (QHostInfo info);

private:
    void        m_runTask                (QUAVMapTask* task);

    void        m_saveTile                (QUAVMapTask* mtask);
    void        m_getTile                (QUAVMapTask* mtask);
    void        m_pruneCache             (QUAVMapTask* mtask);
    bool        m_testTask               (QUAVMapTask* mtask);
    void        m_testInternet           ();
    void        m_deleteBingNoTileTiles  ();

    bool        m_init                   ();
    bool        m_connectDB              ();
    bool        m_createDB               (QSqlDatabase& db, bool createDefault = true);
    void        m_disconnectDB           ();
    quint64     m_getDefaultTileSet      ();
    void        m_updateTotals           ();

signals:
    void        updateTotals            (quint32 totaltiles, quint64 totalsize, quint32 defaulttiles, quint64 defaultsize);
    void        internetStatus          (bool active);

private:
    QQueue<QUAVMapTask*>            m_taskQueue;
    QMutex                          m_taskQueueMutex;
    QWaitCondition                  m_waitc;
    QString                         m_databasePath;
    QScopedPointer<QSqlDatabase>    m_db;
    std::atomic_bool                m_valid;
    bool                            m_failed;
    quint64                         m_defaultSet;
    quint64                         m_totalSize;
    quint32                         m_totalCount;
    quint64                         m_defaultSize;
    quint32                         m_defaultCount;
    time_t                          m_lastUpdate;
    int                             m_updateTimeout;
    int                             m_hostLookupID;
};

#endif // QUAV_TILE_CACHE_WORKER_H
