#pragma once

#include "comm/QUAVMAVLink.h"
#include "Fact.h"
#include "FactMetaData.h"

#include <QMap>
#include <QObject>
#include <QTimer>

class Vehicle;

/// Used to group Facts together into an object hierarachy.

class FactGroup : public QObject
{
    Q_OBJECT

public:
    FactGroup(int updateRateMsecs, const QString& metaDataFile, QObject* parent = nullptr, bool ignoreCamelCase = false);

    Q_PROPERTY(QStringList factNames          READ factNames          NOTIFY factNamesChanged)
    Q_PROPERTY(QStringList factGroupNames     READ factGroupNames     NOTIFY factGroupNamesChanged)
    Q_PROPERTY(bool        telemetryAvailable READ telemetryAvailable NOTIFY telemetryAvailableChanged)

    QStringList factNames            (void)       const { return m_factNames;}
    QStringList factGroupNames       (void)       const { return m_nameToFactGroupMap.keys();}
    bool        telemetryAvailable   (void)       const { return m_telemetryAvailable;}
    const QMap<QString, FactGroup*>& factGroups() const { return m_nameToFactGroupMap;}

    /// Allows a FactGroup to parse incoming messages and fill in values
    virtual void handleMessage(Vehicle* vehicle, mavlink_message_t& message);

signals:
    void factNamesChanged          (void);
    void factGroupNamesChanged     (void);
    void telemetryAvailableChanged (bool telemetryAvailable);

protected slots:
    virtual void m_updateAllValues(void);

protected:
    void m_addFact               (Fact*          fact,  const QString& name);
    void m_addFactGroup          (FactGroup* factGroup, const QString& name);
    void m_setTelemetryAvailable (bool telemetryAvailable);

    int m_updateRateMSecs;

    QMap<QString, Fact*>          m_nameToFactMap;
    QMap<QString, FactGroup*>     m_nameToFactGroupMap;
    QMap<QString, FactMetaData*>  m_nameToFactMetaDataMap;
    QStringList                   m_factNames;

private:
    void m_setupTimer (void);

    bool   m_ignoreCameCase     = false;
    QTimer m_updateTimer;
    bool   m_telemetryAvailable = false;
};

