#include "SettingsFact.h"
#include "QUAVCorePlugin.h"
#include "QUAVApplication.h"

#include <QSettings>
#include <iostream>

SettingsFact::SettingsFact(QObject* parent)
    : Fact(parent)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

SettingsFact::SettingsFact(QString settingsGroup, FactMetaData* metaData, QObject* parent)
    : Fact          (0, metaData->name(), metaData->type(), parent)
    , m_settingsGroup(settingsGroup)
    , m_visible      (true)
{
    QSettings settings;



    if (!m_settingsGroup.isEmpty()) {
        settings.beginGroup(m_settingsGroup);
    }

    // Allow core plugin a chance to override the default value
    m_visible = quavApp()->toolbox()->corePlugin()->adjustSettingMetaData(settingsGroup, *metaData);
    setMetaData(metaData);

    if (metaData->defaultValueAvailable()) {
        QVariant rawDefaultValue = metaData->rawDefaultValue();
        if (quavApp()->runningUnitTests()) {
            // Don't use saved settings
            m_rawValue = rawDefaultValue;
        } else {
            if (m_visible) {
                QVariant typedValue;
                QString errorString;
                metaData->convertAndValidateRaw(settings.value(m_name, rawDefaultValue), true /* conertOnly */, typedValue, errorString);
                m_rawValue = typedValue;
            } else {
                // Setting is not visible, force to default value always
                settings.setValue(m_name, rawDefaultValue);
                m_rawValue = rawDefaultValue;
            }
        }
    }

    connect(this, &Fact::rawValueChanged, this, &SettingsFact::m_rawValueChanged);
}

SettingsFact::SettingsFact(const SettingsFact& other, QObject* parent)
    : Fact(other, parent)
{
    *this = other;
}

const SettingsFact& SettingsFact::operator=(const SettingsFact& other)
{
    Fact::operator=(other);

    m_settingsGroup = other.m_settingsGroup;

    return *this;
}

void SettingsFact::m_rawValueChanged(QVariant value)
{
    QSettings settings;

    if (!m_settingsGroup.isEmpty()) {
        settings.beginGroup(m_settingsGroup);
    }

    settings.setValue(m_name, value);
}
