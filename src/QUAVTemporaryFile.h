#pragma once

#include <QFile>
#include <QObject>

class QUAVTemporaryFile : public QFile {
    Q_OBJECT

public:
    QUAVTemporaryFile(const QString& fileTemplate, QObject* parent = nullptr);

    ~QUAVTemporaryFile();

    bool open(OpenMode openMode = ReadWrite);

private:
    static QString m_newTempFileFullyQualifiedName(const QString& fileTemplate);

    QString m_template;
};
