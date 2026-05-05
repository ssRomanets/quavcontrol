#pragma once

#include <QObject>
#include <QUrl>

/// Represents a Qml component which can be loaded from a resource.
class QmlComponentInfo : public QObject
{
    Q_OBJECT

public:
    QmlComponentInfo(QString title, QUrl url, QUrl icon = QUrl(), QObject* parent = nullptr);

    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QUrl    url   READ url   CONSTANT)
    Q_PROPERTY(QUrl    icon  READ icon  CONSTANT)

    virtual QString title () { return m_title;}
    virtual QUrl url () { return m_url;}
    virtual QUrl icon () { return m_icon;}

protected:
    QString m_title;
    QUrl    m_url;
    QUrl    m_icon;
};


