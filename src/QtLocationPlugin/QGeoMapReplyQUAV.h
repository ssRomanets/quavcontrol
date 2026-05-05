#ifndef QGEOMAPREPLYQUAV_H
#define QGEOMAPREPLYQUAV_H

#include <QtNetwork/QNetworkReply>
#include <QtLocation/private/qgeotiledmapreply_p.h>
#include <QTimer>

#include "QUAVMapEngineData.h"

class QGeoTiledMapReplyQUAV : public QGeoTiledMapReply
{
    Q_OBJECT

public:
    QGeoTiledMapReplyQUAV(
        QNetworkAccessManager* networkmanager, const QNetworkRequest& request, const QGeoTileSpec& spec, QObject* parent = 0
    );
    ~QGeoTiledMapReplyQUAV();
    void abort();

private slots:
    void networkReplyFinished ();
    void networkReplyError(QNetworkReply::NetworkError error);
    void cacheReply (QUAVCacheTile* tile);
    void cacheError (QUAVMapTask::TaskType type, QString errorString);
    void timeout ();

private:
    void m_clearReply();
    void setIgnoreSSLErrorsIfNeeded(QNetworkReply& networkReply);

private:
    QNetworkReply*         m_reply;
    QNetworkRequest        m_request;
    QNetworkAccessManager* m_networkManager;
    QByteArray             m_badMapbox;
    QTimer                 m_timer;
    static QByteArray      m_bingNoTileImage;
    static int             m_requestCount;
};

#endif // QGEOMAPREPLYQUAV_H










