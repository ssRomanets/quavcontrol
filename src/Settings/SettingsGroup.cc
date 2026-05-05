#include "SettingsGroup.h"
#include "QUAVCorePlugin.h"
#include "QUAVApplication.h"

#include <QQmlEngine>
#include <QtQml>

#include <iostream>

static const char* kJsonFile = ":/json/%1.SettingsGroup.json";

SettingsGroup::SettingsGroup(const QString& name, const QString& settingsGroup, QObject* parent)
    : QObject       (parent)
    , m_visible      (quavApp()->toolbox()->corePlugin()->overrideSettingsGroupVisibility(name))
    , m_name         (name)
    , m_settingsGroup(settingsGroup)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    m_nameToMetaDataMap = FactMetaData::createMapFromJsonFile(QString(kJsonFile).arg(name), this);
}

SettingsFact* SettingsGroup::m_createSettingsFact(const QString& factName)
{
    FactMetaData* m = m_nameToMetaDataMap[factName];
    if(!m) {
        qCritical() << "Fact name " << factName << "not found in" << QString(kJsonFile).arg(m_name);
        exit(-1);
    }
    return new SettingsFact(m_settingsGroup, m, this);
}
