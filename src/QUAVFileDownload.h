#pragma once

#include <QNetworkReply>
#include <QNetworkAccessManager>

class QUAVFileDownload : public QNetworkAccessManager
{
    Q_OBJECT

public:
    QUAVFileDownload(QObject* parent = nullptr);

    /// Download the specified remote file.
    ///     @param remoteFile   File to download. Can be http address or file system path.
    ///     @param requestAttributes   Optional request attributes to set
    ///     @param redirect     true: call is internal due to redirect
    /// @return true: Asynchronous download has started, false: Download initialization failed
    bool download(
        const QString& remoteFile,
        const QVector<QPair<QNetworkRequest::Attribute, QVariant>>& requestAttributes = {},
        bool redirect = false
    );

    static void setIgnoreSSLErrorsIfNeeded(QNetworkReply& networkReply);

signals:
    void downloadProgress(qint64 curr, qint64 total);
    void downloadComplete(QString remoteFile, QString localFile, QString errorMsg);

private:
    void m_downloadFinished(void);
    void m_downloadError(QNetworkReply::NetworkError code);

    QString m_originalRemoteFile;
    QVector<QPair<QNetworkRequest::Attribute, QVariant>> m_requestAttributes;
};





