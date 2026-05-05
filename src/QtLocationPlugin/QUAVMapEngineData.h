#ifndef QUAV_MAP_ENGINE_DATA_H
#define QUAV_MAP_ENGINE_DATA_H

#include <QObject>
#include <QString>
#include <QHash>
#include <QDateTime>

#include "QUAVMapUrlEngine.h"

class QUAVCacheTile : public QObject
{
    Q_OBJECT

public:
    QUAVCacheTile(const QString& hash, const QByteArray& img, const QString& format, const QString& type, qulonglong set = UINT64_MAX)
        : m_set(set)
        , m_hash(hash)
        , m_img(img)
        , m_format(format)
        , m_type(type) {}

    QUAVCacheTile(const QString hash, qulonglong set)
        : m_set(set)
        , m_hash(hash) {}

    qulonglong set    () const { return m_set;}
    QString    hash   () { return m_hash;     }
    QByteArray img    () { return m_img;      }
    QString    format () { return m_format;   }
    QString    type   () { return m_type;     }

private:
    qulonglong m_set;
    QString    m_hash;
    QByteArray m_img;
    QString    m_format;
    QString    m_type;
};


class QUAVMapTask : public QObject
{
    Q_OBJECT
public:

    enum TaskType {
        taskInit,
        taskTestInternet,
        taskCacheTile,
        taskFetchTile,
        taskPruneCache
    };

    QUAVMapTask(TaskType type)  : m_type(type) {}
    virtual ~QUAVMapTask() {}

    virtual TaskType    type            () { return m_type; }

    void setError(QString errorString = QString())
    {
        emit error(m_type, errorString);
    }

signals:
    void error          (QUAVMapTask::TaskType type, QString errorString);

private:
    TaskType    m_type;
};

//-----------------------------------------------------------------------------
class QUAVTestInternetTask : public QUAVMapTask
{
    Q_OBJECT
public:
    QUAVTestInternetTask() : QUAVMapTask(QUAVMapTask::taskTestInternet) {}
};


class QUAVFetchTileTask : public QUAVMapTask
{
    Q_OBJECT
public:
    QUAVFetchTileTask(const QString hash)
        : QUAVMapTask(QUAVMapTask::taskFetchTile)
        , m_hash(hash) {}

    ~QUAVFetchTileTask() {}

    void setTileFetched(QUAVCacheTile* tile)  { emit tileFetched(tile); }
    QString hash() { return m_hash;}
signals:
    void tileFetched (QUAVCacheTile* tile);

private:
    QString m_hash;
};


class QUAVSaveTileTask : public QUAVMapTask
{
    Q_OBJECT
public:
    QUAVSaveTileTask(QUAVCacheTile* tile)
            : QUAVMapTask(QUAVMapTask::taskCacheTile)
            , m_tile(tile)
    {}

    ~QUAVSaveTileTask()
    {
        delete m_tile;
        m_tile = nullptr;
    }

    QUAVCacheTile* tile() {return m_tile; }

private:
    QUAVCacheTile* m_tile;
};

class QUAVPruneCacheTask : public QUAVMapTask
{
    Q_OBJECT
public:
    QUAVPruneCacheTask(quint64 amount)
        : QUAVMapTask(QUAVMapTask::taskPruneCache)
        , m_amount(amount)
    {}

    quint64  amount() const{ return m_amount; }

    void setPruned()
    {
        emit pruned();
    }

signals:
    void pruned();

private:
    quint64  m_amount;
};

#endif // QUAV_MAP_ENGINE_DATA_H
