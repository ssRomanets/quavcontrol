
#include "QUAVApplication.h"
#include "SettingsManager.h"

#include <math.h>
#include <QSettings>
#include <QStandardPaths>
#include <QDir>
#include <stdio.h>

#include <iostream>

#include "QUAVMapEngine.h"

Q_DECLARE_METATYPE(QUAVMapTask::TaskType);

static const char* kDbFileName = "qgcMapCache.db";

#define CACHE_PATH_VERSION  "300"

static const char* kMaxDiskCacheKey = "MaxDiskCache";
static const char* kMaxMemCacheKey  = "MaxMemoryCache";

// Singleton
static QUAVMapEngine* kMapEngine = nullptr;

QUAVMapEngine* getQUAVMapEngine()
{
    if(!kMapEngine) kMapEngine = new QUAVMapEngine();
    return kMapEngine;
}

void destroyMapEngine()
{
    delete kMapEngine;
    kMapEngine = nullptr;
}

//-----------------------------------------------------------------------------
QUAVMapEngine::QUAVMapEngine()
    : m_urlFactory(new UrlFactory())
    , m_userAgent("Mozilla/5.0 (Windows NT 6.1; WOW64; rv:31.0) Gecko/20130401 Firefox/31.0")
    , m_maxDiskCache(0)
    , m_maxMemCache(0)
    , m_prunning(false)
    , m_cacheWasReset(false)
    , m_fullMapName("Google Street Map")
{
    qRegisterMetaType<QUAVMapTask::TaskType>();
    connect(&m_worker, &QUAVCacheWorker::updateTotals,   this, &QUAVMapEngine::m_updateTotals);
}

//-----------------------------------------------------------------------------
QUAVMapEngine::~QUAVMapEngine()
{
    m_worker.quit();
    m_worker.wait();
    delete m_urlFactory;
    m_urlFactory = nullptr;
}

void QUAVMapEngine::m_checkWipeDirectory(const QString& dirPath)
{
    QDir dir(dirPath);
    if (dir.exists(dirPath)) {
        m_cacheWasReset = true;
        m_wipeDirectory(dirPath);
    }
}

void QUAVMapEngine::m_wipeOldCaches()
{
    QString oldCacheDir;

    oldCacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/QGCMapCache55");
    m_checkWipeDirectory(oldCacheDir);

    oldCacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/QGCMapCache100");
    m_checkWipeDirectory(oldCacheDir);
}

void QUAVMapEngine::init()
{
    //-- Delete old style caches (if present)
    m_wipeOldCaches();

    QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/QGCMapCache" CACHE_PATH_VERSION);

    if(!QDir::root().mkpath(cacheDir)) {
        qWarning() << "Could not create mapping disk cache directory: " << cacheDir;
        cacheDir = QDir::homePath() + QStringLiteral("/.qgcmapscache/");
        if(!QDir::root().mkpath(cacheDir)) {
            qWarning() << "Could not create mapping disk cache directory: " << cacheDir;
            cacheDir.clear();
        }
    }
    m_cachePath = cacheDir;

    if(!m_cachePath.isEmpty()) {
        m_cacheFile = kDbFileName;
        m_worker.setDatabaseFile(m_cachePath + "/" + m_cacheFile);
        qDebug() << "Map Cache in:" << m_cachePath << "/" << m_cacheFile;
    } else {
        qCritical() << "Could not find suitable map cache directory.";
    }
    QUAVMapTask* task = new QUAVMapTask(QUAVMapTask::taskInit);
    m_worker.enqueueTask(task);
}

bool QUAVMapEngine::m_wipeDirectory(const QString& dirPath)
{
    bool result = true;
    QDir dir(dirPath);
    if (dir.exists(dirPath)) {
        Q_FOREACH(QFileInfo info, dir.entryInfoList(QDir::NoDotAndDotDot | QDir::System | QDir::Hidden  | QDir::AllDirs | QDir::Files, QDir::DirsFirst)) {
            if (info.isDir()) {
                result = m_wipeDirectory(info.absoluteFilePath());
            } else {
                result = QFile::remove(info.absoluteFilePath());
            }
            if (!result) {
                return result;
            }
        }
        result = dir.rmdir(dirPath);
    }
    return result;
}

void QUAVMapEngine::cacheTile(
    const QString& type, int x, int y, int z, const QByteArray& image, const QString& format, qulonglong set
)
{
    QString hash = getTileHash(type, x, y, z);
    cacheTile(type, hash, image, format, set);
}

void QUAVMapEngine::cacheTile(
    const QString& type, const QString& hash, const QByteArray& image, const QString& format, qulonglong set
)
{
    AppSettings* appSettings = quavApp()->toolbox()->settingsManager()->appSettings();
    if (!appSettings->disableAllPersistence()->rawValue().toBool()) {
        QUAVSaveTileTask* task = new QUAVSaveTileTask(new QUAVCacheTile(hash, image, format, type, set));
        m_worker.enqueueTask(task);
    }
}

void QUAVMapEngine::addTask(QUAVMapTask* task)
{
    m_worker.enqueueTask(task);
}

QUAVFetchTileTask* QUAVMapEngine::createFetchTileTask(const QString& type, int x, int y, int z)
{
    QString hash = getTileHash(type, x, y, z);
    QUAVFetchTileTask* task = new QUAVFetchTileTask(hash);
    return task;
}

quint32 QUAVMapEngine::getMaxDiskCache()
{
    if(!m_maxDiskCache) {
        QSettings settings;
        m_maxDiskCache = settings.value(kMaxDiskCacheKey, 1024).toUInt();
    }
    return m_maxDiskCache;
}

quint32 QUAVMapEngine::getMaxMemCache()
{
    if(!m_maxMemCache) {
        QSettings settings;
        m_maxMemCache = settings.value(kMaxMemCacheKey, 128).toUInt();
    }
    //-- Size in MB
    if (m_maxMemCache > 1024)  m_maxMemCache = 1024;
    return m_maxMemCache;
}

QString QUAVMapEngine::getTileHash(const QString& type, int x, int y, int z)
{
    return QString::asprintf("%010d%08d%08d%03d", getQUAVMapEngine()->urlFactory()->getIdFromType(type), x, y, z);
}

//-----------------------------------------------------------------------------
void QUAVMapEngine::m_updateTotals(quint32 totaltiles, quint64 totalsize, quint32 defaulttiles, quint64 defaultsize)
{
    emit updateTotals(totaltiles, totalsize, defaulttiles, defaultsize);
    quint64 maxSize = static_cast<quint64>(getMaxDiskCache()) * 1024L * 1024L;
    if(!m_prunning && defaultsize > maxSize) {
        //-- Prune Disk Cache
        m_prunning = true;
        QUAVPruneCacheTask* task = new QUAVPruneCacheTask(defaultsize - maxSize);
        connect(task, &QUAVPruneCacheTask::pruned, this, &QUAVMapEngine::m_pruned);
        getQUAVMapEngine()->addTask(task);
    }
}

//-----------------------------------------------------------------------------
void QUAVMapEngine::m_pruned()
{
    m_prunning = false;
}

void QUAVMapEngine::testInternet()
{
    m_internetStatus(true);
}

void QUAVMapEngine::m_internetStatus        (bool active)
{
    if (m_isInternetActive != active)
    {
        m_isInternetActive = active;
    }
}


