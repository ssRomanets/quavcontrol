#include "QUAVMapEngine.h"

#include <QVariant>
#include <QtSql/QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>
#include <QApplication>
#include <QFile>
#include <QSettings>

#include <iostream>

#include "time.h"

static const char*      kDefaultSet     = "Default Tile Set";
static const QString    kSession        = QStringLiteral("QGeoTileWorkerSession");

//-- Update intervals

#define LONG_TIMEOUT        5
#define SHORT_TIMEOUT       2

//-----------------------------------------------------------------------------
QUAVCacheWorker::QUAVCacheWorker()
    : m_db(nullptr)
    , m_valid(false)
    , m_failed(false)
    , m_defaultSet(UINT64_MAX)
    , m_totalSize(0)
    , m_totalCount(0)
    , m_defaultSize(0)
    , m_defaultCount(0)
    , m_lastUpdate(0)
    , m_updateTimeout(SHORT_TIMEOUT)
    , m_hostLookupID(0)
{
}

QUAVCacheWorker::~QUAVCacheWorker()
{
}

void QUAVCacheWorker::setDatabaseFile(const QString& path)
{
    m_databasePath = path;
}

void QUAVCacheWorker::quit()
{
    if(m_hostLookupID) {
        QHostInfo::abortHostLookup(m_hostLookupID);
    }
    QMutexLocker lock(&m_taskQueueMutex);
    while(m_taskQueue.count()) {
        QUAVMapTask* task = m_taskQueue.dequeue();
        delete task;
    }
    lock.unlock(); // don't need the lock any more
    if(this->isRunning()) {
        m_waitc.wakeAll();
    }
}

bool QUAVCacheWorker::enqueueTask(QUAVMapTask* task)
{
    //-- If not initialized, the only allowed task is Init
    if(!m_valid && task->type() != QUAVMapTask::taskInit) {
        task->setError("Database Not Initialized");
        task->deleteLater();
        return false;
    }
    QMutexLocker lock(&m_taskQueueMutex);
    m_taskQueue.enqueue(task);
    lock.unlock(); // don't need to hold the mutex any more
    if(this->isRunning()) {
        m_waitc.wakeAll();
    } else {
        this->start(QThread::HighPriority);
    }
    return true;
}

void QUAVCacheWorker::run()
{
    if(!m_valid && !m_failed) {
        m_init();
    }
    if(m_valid) {
        m_connectDB();
    }
    m_deleteBingNoTileTiles();
    QMutexLocker lock(&m_taskQueueMutex);
    while(true) {
        QUAVMapTask* task;
        if(m_taskQueue.count()) {
            task = m_taskQueue.dequeue();

            // Don't need the lock while running the task.
            lock.unlock();
            m_runTask(task);
            lock.relock();
            task->deleteLater();
            //-- Check for update timeout
            size_t count = static_cast<size_t>(m_taskQueue.count());
            if(count > 100) {
                m_updateTimeout = LONG_TIMEOUT;
            } else if(count < 25) {
                m_updateTimeout = SHORT_TIMEOUT;
            }
            if(!count || (time(nullptr) - m_lastUpdate > m_updateTimeout)) {
                if(m_valid) {
                    // _updateTotals() will emit a signal. Don't keep the lock
                    // while any slots process the signal.
                    lock.unlock();
                    m_updateTotals();
                    lock.relock();
                }
            }
        } else {
            //-- Wait a bit before shutting things down
            unsigned long timeoutMilliseconds = 5000;
            m_waitc.wait(lock.mutex(), timeoutMilliseconds);
            //-- If nothing to do, close db and leave thread
            if(!m_taskQueue.count()) {
                break;
            }
        }
    }
    lock.unlock();
    m_disconnectDB();
}

//-----------------------------------------------------------------------------
void QUAVCacheWorker::m_runTask(QUAVMapTask *task)
{
    switch(task->type()) {
        case QUAVMapTask::taskInit:
            return;
        case QUAVMapTask::taskCacheTile:
            m_saveTile(task);
            return;
        case QUAVMapTask::taskFetchTile:
            m_getTile(task);
            return;
        case QUAVMapTask::taskPruneCache:
            m_pruneCache(task);
            return;
        case QUAVMapTask::taskTestInternet:
            m_testInternet();
            return;
    }
    std::cout<<"_runTask given unhandled task type "<<task->type()<<std::endl;
}

void QUAVCacheWorker::m_saveTile(QUAVMapTask* mtask)
{
    if (m_valid) {
        QUAVSaveTileTask* task = static_cast<QUAVSaveTileTask*>(mtask);
        QSqlQuery query(*m_db);
        query.prepare("INSERT INTO Tiles(hash, format, tile, size, type, date) VALUES(?, ?, ?, ?, ?, ?)");
        query.addBindValue(task->tile()->hash());
        query.addBindValue(task->tile()->format());
        query.addBindValue(task->tile()->img());
        query.addBindValue(task->tile()->img().size());
        query.addBindValue(task->tile()->type());
        query.addBindValue(QDateTime::currentDateTime().toSecsSinceEpoch());
        if (query.exec()) {
            quint64 tileID = query.lastInsertId().toULongLong();
            quint64 setID  = task->tile()->set() == UINT64_MAX ? m_getDefaultTileSet() : task->tile()->set();
            QString s = QString("INSERT INTO SetTiles(tileID, setID) VALUES(%1, %2)").arg(tileID).arg(setID);
            query.prepare(s);
            if (!query.exec()) {
                std::cout<<"Map Cache SQL error (add tile into SetTiles):"<<" "<<query.lastError().text().toStdString()<<std::endl;
            }
            std::cout<<"_saveTile() HASH:"<<task->tile()->hash().toStdString()<<std::endl;
        }
    } else {
        std::cout<<"Map Cache SQL error (saveTile() open db):"<<" "<<m_db->lastError().text().toStdString()<<std::endl;
    }
}

void QUAVCacheWorker::m_deleteBingNoTileTiles()
{
    QSettings settings;
    static const char* alreadyDoneKey = "_deleteBingNoTileTilesDone";

    if (settings.value(alreadyDoneKey, false).toBool()) {
        return;
    }
    settings.setValue(alreadyDoneKey, true);

    // Previously we would store these empty tile graphics in the cache. This prevented the ability to zoom beyong the level
    // of available tiles. So we need to remove only of these still hanging around to make higher zoom levels work.
    QFile file(":/res/BingNoTileBytes.dat");
    file.open(QFile::ReadOnly);
    QByteArray noTileBytes = file.readAll();
    file.close();

    QSqlQuery query(*m_db);
    QString s;
    //-- Select tiles in default set only, sorted by oldest.
    s = QString("SELECT tileID, tile, hash FROM Tiles WHERE LENGTH(tile) = %1").arg(noTileBytes.count());
    QList<quint64> idsToDelete;
    if (query.exec(s)) {
        while(query.next()) {
            if (query.value(1).toByteArray() == noTileBytes) {
                idsToDelete.append(query.value(0).toULongLong());
                std::cout<<"_deleteBingNoTileTiles HASH:"<<query.value(2).toString().toStdString()<<std::endl;
            }
        }
        for (const quint64 tileId: idsToDelete) {
            s = QString("DELETE FROM Tiles WHERE tileID = %1").arg(tileId);
            if (!query.exec(s)) {
                std::cout<<"Delete failed"<<std::endl;
            }
        }
    } else {
        std::cout<<"_deleteBingNoTileTiles query failed"<<std::endl;
    }
}

quint64 QUAVCacheWorker::m_getDefaultTileSet()
{
    if(m_defaultSet != UINT64_MAX)  return m_defaultSet;
    QSqlQuery query(*m_db);
    QString s = QString("SELECT setID FROM TileSets WHERE defaultSet = 1");
    if(query.exec(s)) {
        if(query.next()) {
            m_defaultSet = query.value(0).toULongLong();
            return m_defaultSet;
        }
    }
    return 1L;
}

void QUAVCacheWorker::m_getTile(QUAVMapTask* mtask)
{
    if (!m_testTask(mtask)) {   return; }
    bool found = false;
    QUAVFetchTileTask* task = static_cast<QUAVFetchTileTask*>(mtask);
    QSqlQuery query(*m_db);
    QString s = QString("SELECT tile, format, type FROM Tiles WHERE hash = \"%1\"").arg(task->hash());
    if (query.exec(s)) {
        if (query.next()) {
            const QByteArray& array = query.value(0).toByteArray();
            const QString&    format = query.value(1).toString();
            QString type = getQUAVMapEngine()->urlFactory()->getTypeFromId(query.value(2).toInt());
            std::cout<<"m_getTile() (Found in DB) HASH:"<<" "<<task->hash().toStdString()<<std::endl;
            QUAVCacheTile* tile = new QUAVCacheTile(task->hash(), array, format, type);
            task->setTileFetched(tile);
            found = true;
        }
    }
    if (!found) {
//        std::cout<<"m_getTile() (NOT in DB) HASH:"<<task->hash().toStdString()<<std::endl;
        task->setError("Tile not in cache database");
    }
}

//-----------------------------------------------------------------------------
void QUAVCacheWorker::m_updateTotals()
{
    QSqlQuery query(*m_db);
    QString s;
    s = QString("SELECT COUNT(size), SUM(size) FROM Tiles");
    std::cout<<"m_updateTotals(): "<<s.toStdString()<<std::endl;
    if(query.exec(s)) {
        if(query.next()) {
            m_totalCount = query.value(0).toUInt();
            m_totalSize  = query.value(1).toULongLong();
        }
    }
    s = QString("SELECT COUNT(size), SUM(size) FROM Tiles WHERE tileID IN (SELECT A.tileID FROM SetTiles A join SetTiles B on A.tileID = B.tileID WHERE B.setID = %1 GROUP by A.tileID HAVING COUNT(A.tileID) = 1)").arg(m_getDefaultTileSet());
    std::cout<<"m_updateTotals(): "<<s.toStdString()<<std::endl;
    if(query.exec(s)) {
        if(query.next()) {
            m_defaultCount = query.value(0).toUInt();
            m_defaultSize  = query.value(1).toULongLong();
        }
    }
    emit updateTotals(m_totalCount, m_totalSize, m_defaultCount, m_defaultSize);
    m_lastUpdate = time(nullptr);
}

void QUAVCacheWorker::m_pruneCache(QUAVMapTask* mtask)
{
    if(!m_testTask(mtask)) {
        return;
    }
    QUAVPruneCacheTask* task = static_cast<QUAVPruneCacheTask*>(mtask);
    QSqlQuery query(*m_db);
    QString s;
    //-- Select tiles in default set only, sorted by oldest.
    s = QString("SELECT tileID, size, hash FROM Tiles WHERE tileID IN (SELECT A.tileID FROM SetTiles A join SetTiles B on A.tileID = B.tileID WHERE B.setID = %1 GROUP by A.tileID HAVING COUNT(A.tileID) = 1) ORDER BY DATE ASC LIMIT 128").arg(m_getDefaultTileSet());
    qint64 amount = (qint64)task->amount();
    QList<quint64> tlist;
    if(query.exec(s)) {
        while(query.next() && amount >= 0) {
            tlist << query.value(0).toULongLong();
            amount -= query.value(1).toULongLong();
            std::cout<<"m_pruneCache() HASH:"<<query.value(2).toString().toStdString()<<std::endl;
        }
        while(tlist.count()) {
            s = QString("DELETE FROM Tiles WHERE tileID = %1").arg(tlist[0]);
            tlist.removeFirst();
            if(!query.exec(s))
                break;
        }
        task->setPruned();
    }
}

//-----------------------------------------------------------------------------
bool QUAVCacheWorker::m_testTask(QUAVMapTask* mtask)
{
    if(!m_valid) {
        mtask->setError("No Cache Database");
        return false;
    }
    return true;
}

bool QUAVCacheWorker::m_init()
{
    m_failed = false;
    if(!m_databasePath.isEmpty()) {
        std::cout<<"Mapping cache directory:"<<m_databasePath.toStdString()<<std::endl;
        //-- Initialize Database
        if (m_connectDB()) {
            m_valid = m_createDB(*m_db);
            if(!m_valid) {
                m_failed = true;
            }
        } else {
            qCritical() << "Map Cache SQL error (init() open db):" << m_db->lastError();
            m_failed = true;
        }
        m_disconnectDB();
    } else {
        qCritical() << "Could not find suitable cache directory.";
        m_failed = true;
    }
    m_testInternet();
    return m_failed;
}

bool QUAVCacheWorker::m_connectDB()
{
    m_db.reset(new QSqlDatabase(QSqlDatabase::addDatabase("QSQLITE", kSession)));
    m_db->setDatabaseName(m_databasePath);
    m_db->setConnectOptions("QSQLITE_ENABLE_SHARED_CACHE");
    m_valid = m_db->open();
    return m_valid;
}

bool QUAVCacheWorker::m_createDB(QSqlDatabase& db, bool createDefault)
{
    bool res = false;
    QSqlQuery query(db);
    if(!query.exec(
        "CREATE TABLE IF NOT EXISTS Tiles ("
        "tileID INTEGER PRIMARY KEY NOT NULL, "
        "hash TEXT NOT NULL UNIQUE, "
        "format TEXT NOT NULL, "
        "tile BLOB NULL, "
        "size INTEGER, "
        "type INTEGER, "
        "date INTEGER DEFAULT 0)"))
    {
        qWarning() << "Map Cache SQL error (create Tiles db):" << query.lastError().text();
    } else {
        query.exec("CREATE INDEX IF NOT EXISTS hash ON Tiles ( hash, size, type ) ");
             
        if(!query.exec(
            "CREATE TABLE IF NOT EXISTS TileSets ("
            "setID INTEGER PRIMARY KEY NOT NULL, "
            "name TEXT NOT NULL UNIQUE, "
            "typeStr TEXT, "
            "topleftLat REAL DEFAULT 0.0, "
            "topleftLon REAL DEFAULT 0.0, "
            "bottomRightLat REAL DEFAULT 0.0, "
            "bottomRightLon REAL DEFAULT 0.0, "
            "minZoom INTEGER DEFAULT 3, "
            "maxZoom INTEGER DEFAULT 3, "
            "type INTEGER DEFAULT -1, "
            "numTiles INTEGER DEFAULT 0, "
            "defaultSet INTEGER DEFAULT 0, "
            "date INTEGER DEFAULT 0)"))
        {
            qWarning() << "Map Cache SQL error (create TileSets db):" << query.lastError().text();
        } else {
            if(!query.exec(
                "CREATE TABLE IF NOT EXISTS SetTiles ("
                "setID INTEGER, "
                "tileID INTEGER)"))
            {
                qWarning() << "Map Cache SQL error (create SetTiles db):" << query.lastError().text();
            } else {
                if(!query.exec(
                    "CREATE TABLE IF NOT EXISTS TilesDownload ("
                    "setID INTEGER, "
                    "hash TEXT NOT NULL UNIQUE, "
                    "type INTEGER, "
                    "x INTEGER, "
                    "y INTEGER, "
                    "z INTEGER, "
                    "state INTEGER DEFAULT 0)"))
                {
                    qWarning() << "Map Cache SQL error (create TilesDownload db):" << query.lastError().text();
                } else {
                    //-- Database it ready for use
                    res = true;
                }
            }
        }
    }
    //-- Create default tile set
    if(res && createDefault) {
        QString s = QString("SELECT name FROM TileSets WHERE name = \"%1\"").arg(kDefaultSet);
        if(query.exec(s)) {
            if(!query.next()) {
                query.prepare("INSERT INTO TileSets(name, defaultSet, date) VALUES(?, ?, ?)");
                query.addBindValue(kDefaultSet);
                query.addBindValue(1);
                query.addBindValue(QDateTime::currentDateTime().toSecsSinceEpoch());
                if(!query.exec()) {
                    qWarning() << "Map Cache SQL error (Creating default tile set):" << db.lastError();
                    res = false;
                }
            }
        } else {
            qWarning() << "Map Cache SQL error (Looking for default tile set):" << db.lastError();
        }
    }
    if(!res) {
        QFile file(m_databasePath);
        file.remove();
    }
    return res;
}

void QUAVCacheWorker::m_disconnectDB()
{
    if (m_db) {
        m_db.reset();
        QSqlDatabase::removeDatabase(kSession);
    }
}

void QUAVCacheWorker::m_testInternet()
{
    if(!m_hostLookupID) {m_hostLookupID = QHostInfo::lookupHost("www.github.com", this, &QUAVCacheWorker::m_lookupReady); }
}

void QUAVCacheWorker::m_lookupReady(QHostInfo info)
{
    m_hostLookupID = 0;
    if(info.error() == QHostInfo::NoError && info.addresses().size()) {
        auto socket = new QTcpSocket();

        QNetworkProxy tempProxy;
        tempProxy.setType(QNetworkProxy::DefaultProxy);
        socket->setProxy(tempProxy);
        socket->connectToHost(info.addresses().first(), 80);
        connect(socket, &QTcpSocket::connected, this, [this, socket] {
            std::cout<<"Yes Internet Access"<<std::endl;
            emit internetStatus(true);
            socket->deleteLater();
        });
        connect(socket, &QAbstractSocket::errorOccurred, this, [this, socket](QAbstractSocket::SocketError error) {
            std::cout<<"No internet connection, reason:"<<" "<<error<<std::endl;
            emit internetStatus(false);
            socket->deleteLater();
        });
    } else {
        std::cout<<"No Internet Access"<<std::endl;
        emit internetStatus(false);
    }
}
