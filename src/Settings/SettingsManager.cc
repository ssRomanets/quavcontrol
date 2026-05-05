
#include "SettingsManager.h"

#include <QQmlEngine>
#include <QtQml>

SettingsManager::SettingsManager(QUAVApplication* app, QUAVToolbox* toolbox)
    : QUAVTool(app, toolbox)
    , m_appSettings           (nullptr)
    , m_unitsSettings         (nullptr)
    , m_autoConnectSettings   (nullptr)
    , m_flightMapSettings     (nullptr)
    , m_flyViewSettings       (nullptr)
{
}

void SettingsManager::setToolbox(QUAVToolbox *toolbox)
{
    QUAVTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<SettingsManager>("QUAVControl.SettingsManager", 1, 0, "SettingsManager", "Reference only");

    m_unitsSettings       =                new UnitsSettings       (this);
    m_appSettings         =                new AppSettings         (this);
    m_autoConnectSettings =                new AutoConnectSettings (this);
    m_flightMapSettings   =                new FlightMapSettings   (this);
    m_flyViewSettings     =                new FlyViewSettings     (this);
}










