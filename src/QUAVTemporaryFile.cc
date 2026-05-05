#include "QUAVTemporaryFile.h"

#include <QDir>
#include <QRandomGenerator>
#include <QStandardPaths>

QUAVTemporaryFile::QUAVTemporaryFile(const QString& fileTemplate, QObject* parent)
                 : QFile(parent)
                 , m_template(fileTemplate)
{}

QUAVTemporaryFile::~QUAVTemporaryFile() {}

bool QUAVTemporaryFile::open(QFile::OpenMode openMode)
{
    setFileName(m_newTempFileFullyQualifiedName(m_template));
    return QFile::open(openMode);
}

QString QUAVTemporaryFile::m_newTempFileFullyQualifiedName(const QString& fileTemplate)
{
    QString nameTemplate = fileTemplate;
    QDir tempDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation));

    // Generate unique, non-existing filename
    static const char rgDigits[] = "0123456789";
    QString tempFilename;

    do {
        QString uniqueStr;
        for (int i=0; i<6; i++) {  uniqueStr += rgDigits[QRandomGenerator::global()->generate() % 10]; }

        if (fileTemplate.contains("XXXXXX")) { tempFilename = nameTemplate.replace("XXXXXX", uniqueStr, Qt::CaseSensitive);}
        else {                                 tempFilename = nameTemplate + uniqueStr;}
    } while (tempDir.exists(tempFilename));

    return tempDir.filePath(tempFilename);
}
