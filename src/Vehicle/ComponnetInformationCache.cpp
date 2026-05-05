#include "ComponentInformationCache.h"

ComponentInformationCache::ComponentInformationCache(const QDir& path, int maxNumFiles)
                         : m_path(path)
                         , m_maxNumFiles(maxNumFiles)
{
    initializeDirectory();
}

ComponentInformationCache& ComponentInformationCache::defaultInstance()
{
    QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QLatin1String("/QUAVCompInfoCache");
    static ComponentInformationCache instance(cacheDir, 50);
    return instance;
}

QString ComponentInformationCache::metaFileName(const QString& fileTag)
{
    return m_path.filePath(fileTag+m_metaExtension);
}

QString ComponentInformationCache::dataFileName(const QString& fileTag)
{
    return m_path.filePath(fileTag+m_cacheExtension);
}

QString ComponentInformationCache::access(const QString& fileTag)
{
    QFile meta(metaFileName(fileTag));
    QFile data(dataFileName(fileTag));
    if (!meta.exists() || !data.exists()) {
//        qDebug() << "Cache miss for" << fileTag;
        return "";
    }

//    qDebug() << "Cache hit for" << fileTag;

    // mark access
    Meta m{};
    AccessCounterType previousCounter = -1;
    if (meta.open(QIODevice::ReadWrite)) {
        if (meta.read((char*)&m, sizeof(m)) == sizeof(m)) {
            previousCounter = m.accessCounter;
            m.accessCounter = m_nextAccessCounter;
            meta.seek(0);
            if (meta.write((const char*)&m, sizeof(m)) != sizeof(m)) {
                qWarning() << "Meta write failed" << meta.fileName() << meta.errorString();
            }
        } else {
            qWarning() << "Meta read failed" << meta.fileName() << meta.errorString();
        }
    } else {
        qWarning() << "Failed to open" << meta.fileName() << meta.errorString();
    }

    m_cachedFiles.remove(previousCounter);
    m_cachedFiles[m_nextAccessCounter] = fileTag;
    ++m_nextAccessCounter;

    return data.fileName();
}

QString ComponentInformationCache::insert(const QString& fileTag, const QString& fileName)
{
    QFile meta(metaFileName(fileTag));
    QFile data(dataFileName(fileTag));
    QFile fileToCache(fileName);

    if (meta.exists() || data.exists()) {
//        qDebug() << "Not inserting, entry already exists" << fileTag;
        fileToCache.remove();
        return data.fileName();
    }

    // move the file to the cache location
    if (!fileToCache.rename(data.fileName())) {
        qWarning() << "File rename failed from:to" << fileName << data.fileName();
        return "";
    }

    // write meta data
    Meta m{};
    m.accessCounter = m_nextAccessCounter;
    if (meta.open(QIODevice::WriteOnly)) {
        if (meta.write((const char*)&m, sizeof(m)) != sizeof(m)) {
            qWarning() << "Meta write failed" << meta.fileName() << meta.errorString();
        }
        meta.close();
    } else {
        qWarning() << "Failed to open" << meta.fileName() << meta.errorString();
    }

    // update internal data
    m_cachedFiles[m_nextAccessCounter++] = fileTag;
    ++m_numFiles;

    removeOldEntries();
    return data.fileName();
}

void ComponentInformationCache::initializeDirectory()
{
    if (!m_path.exists()) {
        QDir d;
        if (!d.mkpath(m_path.path())) {
            qWarning() << "Failed to create dir" << m_path.path();
        }
    }

    QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot;
    QDirIterator  it(m_path.path(), filters, QDirIterator::NoIteratorFlags);

    while (it.hasNext()) {
        QString path = it.next();

        if (path.endsWith(m_metaExtension)) {
            QFile meta(path);
            QFile data(path.mid(0, path.length() - strlen(m_metaExtension)) + m_cacheExtension);
            bool  validationFailed = false;
            if (!data.exists()) {validationFailed = true;}

            // read meta + validate
            Meta m{};
            const uint32_t expectedMagic   = m.magic;
            const uint32_t expectedVersion = m.version;
            if (meta.open(QIODevice::ReadOnly)) {

                if (meta.read((char*)&m, sizeof(m)) == sizeof(m)) {
                    if (m.magic != expectedMagic || m.version != expectedVersion) {validationFailed = true;}
                }
                else {validationFailed = true;}

                meta.close();
            } else {
                validationFailed = true;
            }

            if (validationFailed) {
                qWarning() << "Validation failed, removing cache files" << path;
                meta.remove();
                data.remove();
            } else {
                // extract the tag
                QString tag = it.fileName();
                tag   = tag.mid(0, tag.length() - strlen(m_metaExtension));
                m_cachedFiles[m.accessCounter] = tag;

//                qDebug() << "Found cached file:counter" << meta.fileName() << m.accessCounter;

                if (m.accessCounter >= m_nextAccessCounter) {
                    m_nextAccessCounter = m.accessCounter + 1;
                }
            }

        } else if (!path.endsWith(m_cacheExtension)) {
            QFile::remove(path);
        }
    }

    m_numFiles = m_cachedFiles.size();
    removeOldEntries();
}

void ComponentInformationCache::removeOldEntries()
{
    while (m_numFiles > m_maxNumFiles) {
        auto  iter = m_cachedFiles.begin();
        QFile meta(metaFileName(iter.value()));
        QFile data(dataFileName(iter.value()));
//        qDebug() << "Removing cache entry num:counter:file" << m_numFiles << iter.key() << iter.value();
        meta.remove();
        data.remove();

        m_cachedFiles.erase(iter);
        --m_numFiles;
    }
}





