#include "AutoConnectSettings.h"
#include "comm/LinkManager.h"

#include <QQmlEngine>
#include <QtQml>

DECLARE_SETTINGGROUP(AutoConnect, "LinkManager")
{
    qmlRegisterUncreatableType<AutoConnectSettings>("QUAVControl.SettingsManager", 1, 0, "AutoConnectSettings", "REference only"); \
}

DECLARE_SETTINGSFACT_NO_FUNC(AutoConnectSettings, autoConnectPixhawk)
{
    if (!m_autoConnectPixhawkFact) {
        m_autoConnectPixhawkFact = m_createSettingsFact(autoConnectPixhawkName);
    }
    return m_autoConnectPixhawkFact;
}
