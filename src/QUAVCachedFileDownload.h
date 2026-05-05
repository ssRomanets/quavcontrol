#pragma once

#include "QUAVFileDownload.h"

#include <QNetworkDiskCache>

class QUAVCachedFileDownload : public QObject
{
    Q_OBJECT

public:
    QUAVCachedFileDownload(QObject* parent, const QString& cacheDirectory);

    /// Download the specified remote file.
    ///     @param url   File to download
    ///     @param maxCacheAgeSec Maximum age of cached item in seconds
    /// @return true: Asynchronous download has started, false: Download initialization failed
    bool download(const QString& url, int maxCacheAgeSec);

signals:
    void downloadComplete(QString remoteFile, QString localFile, QString errorMsg);

private:
    void onDownloadCompleted(QString remoteFile, QString localFile, QString errorMsg);

    QUAVFileDownload*  m_fileDownload;
    QNetworkDiskCache* m_diskCache;
    bool m_downloadFromNetwork {false};
};
