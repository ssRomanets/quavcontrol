#include "QUAVMapEngine.h"
#include "QGeoMapReplyQUAV.h"

#include <QtLocation/private//qgeotilespec_p.h>
#include <QtNetwork/QNetworkAccessManager>

#include <iostream>

int        QGeoTiledMapReplyQUAV::m_requestCount = 0;
QByteArray QGeoTiledMapReplyQUAV::m_bingNoTileImage;

QGeoTiledMapReplyQUAV::QGeoTiledMapReplyQUAV(
        QNetworkAccessManager* networkManager, const QNetworkRequest& request, const QGeoTileSpec& spec, QObject* parent
    )
    : QGeoTiledMapReply(spec, parent)
    , m_reply(nullptr)
    , m_request(request)
    , m_networkManager(networkManager)
{
    if (m_bingNoTileImage.count() == 0) {
        QFile file(":/res/BingNoTileBytes.dat");
        file.open(QFile::ReadOnly);
        m_bingNoTileImage = file.readAll();
        file.close();
    }

    if (m_request.url().isEmpty()) {
        if (!m_badMapbox.size()) {
            QFile b(":/res/motile.png");
            if (b.open(QFile::ReadOnly)) m_badMapbox = b.readAll();
        }
        setMapImageData(m_badMapbox);
        setMapImageFormat("png");
        setCached(false);
    } else {
        QUAVFetchTileTask* task = getQUAVMapEngine()->createFetchTileTask(
            getQUAVMapEngine()->urlFactory()->getTypeFromId(spec.mapId()), spec.x(), spec.y(), spec.zoom()
        );
        connect(task, &QUAVFetchTileTask::tileFetched, this, &QGeoTiledMapReplyQUAV::cacheReply);
        connect(task, &QUAVMapTask::error, this, &QGeoTiledMapReplyQUAV::cacheError);
        getQUAVMapEngine()->addTask(task);
    }
}

QGeoTiledMapReplyQUAV::~QGeoTiledMapReplyQUAV()
{
    m_clearReply();
}

void QGeoTiledMapReplyQUAV::m_clearReply()
{
    m_timer.stop();
    if (m_reply) {
        m_reply->deleteLater();
        m_reply = nullptr;
        m_requestCount--;
    }
}

void QGeoTiledMapReplyQUAV::abort()
{
    m_timer.stop();
    if (m_reply) m_reply->abort();
    emit aborted();
}

void QGeoTiledMapReplyQUAV::networkReplyFinished()
{
    m_timer.stop();
    if (!m_reply) {
        emit aborted();
        return;
    }
    if (m_reply->error() != QNetworkReply::NoError) {
        emit aborted();
        return;
    }

    QByteArray a = m_reply->readAll();
    UrlFactory* urlFactory = getQUAVMapEngine()->urlFactory();
    QString format = urlFactory->getImageFormat(tileSpec().mapId(), a);

    //-- Test for a specialized, elevation data (not map tile)
    if (getQUAVMapEngine()->urlFactory()->isElevation(tileSpec().mapId())) {

    } else {
        MapProvider* mapProvider = urlFactory->getMapProviderFromId(tileSpec().mapId());
        if (mapProvider && mapProvider->m_isBingProvider() && a.size() && m_bingNoTileImage.size() && a == m_bingNoTileImage)
        {
            // Bing doesn't return an error if you request a tile above supported zoom level
            // It instead returns an image of a missing tile graphic. We need to detect that
            // and error out so Qt will deal with zooming correctly even if it doesn't have the tile.
            // This allows us to zoom up to level 23 even though the tiles don't actually exist
            setError(QGeoTiledMapReply::CommunicationError, "Bing tile above zoom level");
        } else {
            //-- This is a map tile. Process and cache it if valid.
            setMapImageData(a);
            if (!format.isEmpty()) {
                setMapImageFormat(format);
                getQUAVMapEngine()->cacheTile(
                    getQUAVMapEngine()->urlFactory()->getTypeFromId(tileSpec().mapId()),
                    tileSpec().x(), tileSpec().y(), tileSpec().zoom(), a, format
                );
            }
        }
        setFinished(true);
    }
    m_clearReply();
}

void QGeoTiledMapReplyQUAV::networkReplyError(QNetworkReply::NetworkError error)
{
    m_timer.stop();
    if (!m_reply) { return; }

    //-- Test for a specialized, elevation data (not map tile)
    if (getQUAVMapEngine()->urlFactory()->isElevation(tileSpec().mapId())) {
        std::cout<<"emit terrainDone(QByteArray(), error);"<<std::endl;
    } else {
        if (error != QNetworkReply::OperationCanceledError) {
            std::cout<<"Fetch tile error: "<<m_reply->errorString().toStdString()<<std::endl;
            setError(QGeoTiledMapReply::CommunicationError, m_reply->errorString());
        }
        setFinished(true);
    }
    m_clearReply();
}

void QGeoTiledMapReplyQUAV::cacheError(QUAVMapTask::TaskType type, QString)
{
    std::cout<<"void QGeoTiledMapReplyQUAV::cacheError(QUAVMapTask::TaskType type, QString)"<<std::endl;

    if (!getQUAVMapEngine()->isInternetActive()) {
        std::cout<<"!getQUAVMapEngine()->isInternetActive()"<<std::endl;

        if (getQUAVMapEngine()->urlFactory()->isElevation(tileSpec().mapId())) {

        } else {
            setError(QGeoTiledMapReply::CommunicationError, "Network not available");
            setFinished(true);
        }
    } else {
        std::cout<<"getQUAVMapEngine()->isInternetActive()"<<std::endl;

        if (type != QUAVMapTask::taskFetchTile) {
            std::cout<<"QGeoTiledMapReplyQGC::cacheError() for wrong task"<<std::endl;
        }

        QNetworkProxy proxy = m_networkManager->proxy();
        QNetworkProxy tProxy;
        tProxy.setType(QNetworkProxy::DefaultProxy);
        m_networkManager->setProxy(tProxy);

        m_reply = m_networkManager->get(m_request);
        m_reply->setParent(nullptr);

//        setIgnoreSSLErrorsIfNeeded(*m_reply);

        connect(m_reply, &QNetworkReply::finished, this, &QGeoTiledMapReplyQUAV::networkReplyFinished);
        connect(m_reply, SIGNAL(error(QNetworkReply::NetworkError)), this, SLOT(networkReplyError(QNetworkReply::NetworkError)));
        m_networkManager->setProxy(proxy);

//        connect(&m_timer, &QTimer::timeout, this, &QGeoTiledMapReplyQUAV::timeout);
//        m_timer.setSingleShot(true);
//        m_timer.start(1000);
//        m_requestCount++;
    }

}

void QGeoTiledMapReplyQUAV::cacheReply(QUAVCacheTile* tile)
{
    if (getQUAVMapEngine()->urlFactory()->isElevation(tileSpec().mapId())) {

    } else {
        setMapImageData(tile->img());
        setMapImageFormat(tile->format());
        setFinished(true);
        setCached(true);
    }
    tile->deleteLater();
}

void QGeoTiledMapReplyQUAV::timeout()
{
    if (m_reply) { m_reply->abort();}
    emit aborted();
}

void QGeoTiledMapReplyQUAV::setIgnoreSSLErrorsIfNeeded(QNetworkReply& networkReply)
{
    // Some systems (like Ubuntu 22.04) only ship with OpenSSL 3.x, however Qt 5.15.2 links against OpenSSL 1.x.
    // This results in unresolved symbols for EVP_PKEY_base_id and SSL_get_peer_certificate.
    // To still get a connection we have to ignore certificate verification (connection is still encrypted but open to MITM attacks)
    // See https://bugreports.qt.io/browse/QTBUG-115146
    const bool sslLibraryBuildIs1x = (QSslSocket::sslLibraryBuildVersionNumber() & 0xf0000000) == 0x10000000;
    const bool sslLibraryIs3x = (QSslSocket::sslLibraryVersionNumber() & 0xf0000000) == 0x30000000;
    if (sslLibraryBuildIs1x && sslLibraryIs3x) {
        //qWarning() << "Ignoring ssl certificates due to OpenSSL version mismatch";
        QList<QSslError> errorsThatCanBeIgnored;
        errorsThatCanBeIgnored << QSslError(QSslError::NoPeerCertificate);
        networkReply.ignoreSslErrors(errorsThatCanBeIgnored);
    }
}

