#ifndef QGEOCODEREPLYQGC_H
#define QGEOCODEREPLYQGC_H

#include <QtNetwork/QNetworkReply>
#include <QtLocation/QGeoCodeReply>

class QGeoCodeReplyQUAV : public QGeoCodeReply
{
    Q_OBJECT

public:
    explicit QGeoCodeReplyQUAV(QNetworkReply *reply, QObject *parent = 0);
    ~QGeoCodeReplyQUAV();

    void abort();

private Q_SLOTS:
    void networkReplyFinished();
    void networkReplyError(QNetworkReply::NetworkError error);

private:
    QNetworkReply *m_reply;
};

#endif // QGEOCODEREPLYQGC_H
