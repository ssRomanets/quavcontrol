#include "FactGroup.h"
#include "Vehicle/Vehicle.h"

#include <QQmlEngine>

FactGroup::FactGroup(int updateRateMsecs, const QString& metaDataFile, QObject* parent, bool ignoreCameCase)
         : QObject(parent)
         , m_updateRateMSecs(updateRateMsecs)
         , m_ignoreCameCase(ignoreCameCase)
{
//    qDebug()<<"FactGroup::FactGroup"<<" "<<metaDataFile;
    m_setupTimer();
    m_nameToFactMetaDataMap = FactMetaData::createMapFromJsonFile(metaDataFile, this);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

void FactGroup::m_setupTimer()
{
    if (m_updateRateMSecs > 0) {
        connect(&m_updateTimer, &QTimer::timeout, this, &FactGroup::m_updateAllValues);
        m_updateTimer.setSingleShot(false);
        m_updateTimer.setInterval(m_updateRateMSecs);
        m_updateTimer.start();
    }
}

void FactGroup::m_addFact(Fact* fact, const QString& name)
{
    if (m_nameToFactMap.contains(name)) {
        qWarning()<<"Duplicate Fact"<<name;
        return;
    }

    fact->setSendValueChangedSignals(m_updateRateMSecs == 0);
    if (m_nameToFactMetaDataMap.contains(name)) { fact->setMetaData(m_nameToFactMetaDataMap[name], true);}

    m_nameToFactMap[name] = fact;
    m_factNames.append(name);

    emit factNamesChanged();
}

void FactGroup::m_addFactGroup(FactGroup* factGroup, const QString& name)
{
    if (m_nameToFactGroupMap.contains(name)) {
        qWarning()<<"Duplicate FactGroup"<<name;
        return;
    }
    m_nameToFactGroupMap[name] = factGroup;
    emit factGroupNamesChanged();
}

void FactGroup::m_updateAllValues(void)
{
    for (Fact* fact: m_nameToFactMap) {
        fact->sendDeferredValueChangedSignal();
    }
}

void FactGroup::handleMessage(Vehicle* vehicle, mavlink_message_t& message){}

void FactGroup::m_setTelemetryAvailable (bool telemetryAvailable)
{
    if (telemetryAvailable != m_telemetryAvailable) {
        m_telemetryAvailable = telemetryAvailable;
        emit telemetryAvailableChanged(m_telemetryAvailable);
    }
}
