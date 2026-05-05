#include "GoogleMapProvider.h"
#include <QtGlobal>
#include <QSslConfiguration>
#include "QUAVMapEngine.h"

GoogleMapProvider::GoogleMapProvider(
        const QString& imageFormat, const quint32 averageSize, const QGeoMapType::MapStyle mapType, QObject* parent
    )
    : MapProvider(QStringLiteral("https://www.google.com/maps/preview"), imageFormat, averageSize, mapType, parent)
    , m_googleVersionRetrieved(false)
    , m_googleReply(nullptr)
{
    // Google version strings
    m_versionGoogleMap       = QStringLiteral("m@354000000");
    m_versionGoogleSatellite = QStringLiteral("692");
    m_versionGoogleLabels    = QStringLiteral("h@336");
    m_versionGoogleTerrain   = QStringLiteral("t@354,r@354000000");
    m_versionGoogleHybrid    = QStringLiteral("y");
    m_secGoogleWord          = QStringLiteral("Galileo");
}

GoogleMapProvider::~GoogleMapProvider(){
    if (m_googleReply) m_googleReply->deleteLater();
}

void GoogleMapProvider::m_getSecGoogleWords(const int x, const int y, QString& sec1, QString& sec2) const {
    sec1       = QStringLiteral(""); // after &x=...
    sec2       = QStringLiteral(""); // after &zoom=...
    int seclen = ((x * 3) + y) % 8;
    sec2       = m_secGoogleWord.left(seclen);
    if (y >= 10000 && y < 100000) {
        sec1 = QStringLiteral("&s=");
    }
}

void GoogleMapProvider::m_networkReplyError(QNetworkReply::NetworkError error) {
    qWarning() << "Could not connect to google maps. Error:" << error;
    if (m_googleReply) {
        m_googleReply->deleteLater();
        m_googleReply = nullptr;
    }
}

void GoogleMapProvider::m_replyDestroyed() {
    m_googleReply = nullptr;
}

void GoogleMapProvider::m_googleVersionCompleted() {
    if (!m_googleReply || (m_googleReply->error() != QNetworkReply::NoError)) {
        qDebug() << "Error collecting Google maps version info";
        return;
    }
    const QString html = QString(m_googleReply->readAll());

#if defined(DEBUG_GOOGLE_MAPS)
    QString filename = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    filename += QStringLiteral("/google.output");
    QFile file(filename);
    if (file.open(QIODevice::ReadWrite)) {
        QTextStream stream(&file);
        stream << html << endl;
    }
#endif

    QRegExp reg(QStringLiteral("\"*https?://mt\\D?\\d..*/vt\\?lyrs=m@(\\d*)"), Qt::CaseInsensitive);
    if (reg.indexIn(html) != -1) {
        m_versionGoogleMap = QString(QStringLiteral("m@%1")).arg(reg.capturedTexts().value(1, QString()));
    }
    reg = QRegExp(QStringLiteral("\"*https?://khm\\D?\\d.googleapis.com/kh\\?v=(\\d*)"), Qt::CaseInsensitive);
    if (reg.indexIn(html) != -1) { m_versionGoogleSatellite = reg.capturedTexts().value(1);}
    reg = QRegExp(QStringLiteral("\"*https?://mt\\D?\\d..*/vt\\?lyrs=t@(\\d*),r@(\\d*)"), Qt::CaseInsensitive);
    if (reg.indexIn(html) != -1) {
        const QStringList gc  = reg.capturedTexts();
        m_versionGoogleTerrain = QString(QStringLiteral("t@%1,r@%2")).arg(gc.value(1), gc.value(2));
    }
    m_googleReply->deleteLater();
    m_googleReply = nullptr;
}

void GoogleMapProvider::m_tryCorrectGoogleVersions(QNetworkAccessManager* networkManager)
{
    QMutexLocker locker(&m_googleVersionMutex);
    if (m_googleVersionRetrieved) {  return; }
    m_googleVersionRetrieved = true;
    if (networkManager) {
        QNetworkRequest qheader;
        QNetworkProxy   proxy = networkManager->proxy();
        QNetworkProxy   tProxy;
        tProxy.setType(QNetworkProxy::DefaultProxy);
        networkManager->setProxy(tProxy);
        QSslConfiguration conf = qheader.sslConfiguration();
        conf.setPeerVerifyMode(QSslSocket::VerifyNone);
        qheader.setSslConfiguration(conf);
        const QString url = QStringLiteral("http://maps.google.com/maps/api/js?v=3.2&sensor=false");
        qheader.setUrl(QUrl(url));
        QByteArray ua;
        ua.append(getQUAVMapEngine()->userAgent().toLatin1());
        qheader.setRawHeader("User-Agent", ua);
        m_googleReply = networkManager->get(qheader);
        connect(m_googleReply, &QNetworkReply::finished, this, &GoogleMapProvider::m_googleVersionCompleted);
        connect(m_googleReply, &QNetworkReply::destroyed, this, &GoogleMapProvider::m_replyDestroyed);
        connect(m_googleReply, &QNetworkReply::errorOccurred, this, &GoogleMapProvider::m_networkReplyError);
        networkManager->setProxy(proxy);
    }
}


QString GoogleStreetMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    // http://mt1.google.com/vt/lyrs=m
    QString server  = QStringLiteral("mt");
    QString request = QStringLiteral("vt");
    QString sec1; // after &x=...
    QString sec2; // after &zoom=...
    m_getSecGoogleWords(x, y, sec1, sec2);
    m_tryCorrectGoogleVersions(networkManager);
    return QString(QStringLiteral("http://%1%2.google.com/%3/lyrs=%4&hl=%5&x=%6%7&y=%8&z=%9&s=%10"))
        .arg(server)
        .arg(m_getServerNum(x, y, 4))
        .arg(request)
        .arg(m_versionGoogleMap)
        .arg(m_language)
        .arg(x)
        .arg(sec1)
        .arg(y)
        .arg(zoom)
        .arg(sec2);
}

QString GoogleSatelliteMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    // http://mt1.google.com/vt/lyrs=s
    QString server  = QStringLiteral("khm");
    QString request = QStringLiteral("kh");
    QString sec1; // after &x=...
    QString sec2; // after &zoom=...
    m_getSecGoogleWords(x, y, sec1, sec2);
    m_tryCorrectGoogleVersions(networkManager);
    return QString(QStringLiteral("http://%1%2.google.com/%3/v=%4&hl=%5&x=%6%7&y=%8&z=%9&s=%10"))
        .arg(server)
        .arg(m_getServerNum(x, y, 4))
        .arg(request)
        .arg(m_versionGoogleSatellite)
        .arg(m_language)
        .arg(x)
        .arg(sec1)
        .arg(y)
        .arg(zoom)
        .arg(sec2);
}

QString GoogleLabelsMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    QString server  = "mts";
    QString request = "vt";
    QString sec1; // after &x=...
    QString sec2; // after &zoom=...
    m_getSecGoogleWords(x, y, sec1, sec2);
    m_tryCorrectGoogleVersions(networkManager);
    return QString(QStringLiteral("http://%1%2.google.com/%3/lyrs=%4&hl=%5&x=%6%7&y=%8&z=%9&s=%10"))
        .arg(server)
        .arg(m_getServerNum(x, y, 4))
        .arg(request)
        .arg(m_versionGoogleLabels)
        .arg(m_language)
        .arg(x)
        .arg(sec1)
        .arg(y)
        .arg(zoom)
        .arg(sec2);
}

QString GoogleTerrainMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    QString server  = QStringLiteral("mt");
    QString request = QStringLiteral("vt");
    QString sec1; // after &x=...
    QString sec2; // after &zoom=...
    m_getSecGoogleWords(x, y, sec1, sec2);
    m_tryCorrectGoogleVersions(networkManager);
    return QString(QStringLiteral("http://%1%2.google.com/%3/v=%4&hl=%5&x=%6%7&y=%8&z=%9&s=%10"))
        .arg(server)
        .arg(m_getServerNum(x, y, 4))
        .arg(request)
        .arg(m_versionGoogleTerrain)
        .arg(m_language)
        .arg(x)
        .arg(sec1)
        .arg(y)
        .arg(zoom)
        .arg(sec2);
}

QString GoogleHybridMapProvider::m_getURL(const int x, const int y, const int zoom, QNetworkAccessManager* networkManager) {
    QString server = QStringLiteral("mt");
    QString request = QStringLiteral("vt");
    QString sec1; // after &x=...
    QString sec2; // after &zoom=...
    m_getSecGoogleWords(x, y, sec1, sec2);
    m_tryCorrectGoogleVersions(networkManager);
    return QString(QStringLiteral("http://%1%2.google.com/%3/lyrs=%4&hl=%5&x=%6%7&y=%8&z=%9&s=%10"))
        .arg(server)
        .arg(m_getServerNum(x, y, 4))
        .arg(request)
        .arg(m_versionGoogleHybrid)
        .arg(m_language)
        .arg(x)
        .arg(sec1)
        .arg(y)
        .arg(zoom)
        .arg(sec2);
}
