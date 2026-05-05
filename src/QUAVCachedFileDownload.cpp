#include "QUAVCachedFileDownload.h"

QUAVCachedFileDownload::QUAVCachedFileDownload(QObject* parent, const QString& cacheDirectory)
                       : QObject(parent)
                       , m_fileDownload(new QUAVFileDownload(this))
                       , m_diskCache(new QNetworkDiskCache(this))
{
    m_diskCache->setCacheDirectory(cacheDirectory);
    m_fileDownload->setCache(m_diskCache);

    connect(m_fileDownload, &QUAVFileDownload::downloadComplete, this, &QUAVCachedFileDownload::onDownloadCompleted);
}

bool QUAVCachedFileDownload::download(const QString& url, int maxCacheAgeSec)
{
    m_downloadFromNetwork = false;

    // Check cache
    QNetworkCacheMetaData metadata = m_diskCache->metaData(url);
    if (metadata.isValid() && metadata.attributes().contains(QNetworkRequest::Attribute::User)) {

        // We want the following behavior:
        // - Use the cached file if not older than maxCacheAgeSec
        // - Otherwise try to download the file, but still use the cached file if there's no connection

        QDateTime creationTime = metadata.attributes().find(QNetworkRequest::Attribute::User)->toDateTime();
        bool expired           = creationTime.addSecs(maxCacheAgeSec) < QDateTime::currentDateTime();

        if (expired) {
            // Force network download, as Qt would still use the cache otherwise (w/o checking the remote)
            auto attributes =
                    QVector{qMakePair(QNetworkRequest::CacheLoadControlAttribute, QVariant{QNetworkRequest::AlwaysNetwork})};
            m_downloadFromNetwork = true;
            return m_fileDownload->download(url, attributes);
        }

        auto attributes = QVector{qMakePair(QNetworkRequest::CacheLoadControlAttribute, QVariant{QNetworkRequest::PreferCache})};
        return m_fileDownload->download(url, attributes);

    } else {
        return m_fileDownload->download(url);
    }
}

void QUAVCachedFileDownload::onDownloadCompleted(QString remoteFile, QString localFile, QString errorMsg)
{
    // Set cache creation time if not set already (the Qt docs mention there's a creation time, but I could not find any API)
    QNetworkCacheMetaData metadata = m_diskCache->metaData(remoteFile);
    if (metadata.isValid() && !metadata.attributes().contains(QNetworkRequest::Attribute::User)) {
        QNetworkCacheMetaData::AttributesMap attributes = metadata.attributes();
        attributes.insert(QNetworkRequest::Attribute::User, QDateTime::currentDateTime());
        metadata.setAttributes(attributes);
        m_diskCache->updateMetaData(metadata);
    }

    // If we forced network download, but it failed, try again with the cache
    if (m_downloadFromNetwork && !errorMsg.isEmpty()) {
        m_downloadFromNetwork = false;
        if (!m_fileDownload->download(remoteFile)) { emit downloadComplete(remoteFile, localFile, errorMsg); }
    }
    else { emit downloadComplete(remoteFile, localFile, errorMsg);  }
}

