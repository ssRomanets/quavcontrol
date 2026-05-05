#ifndef SettingsManager_H
#define SettingsManager_H

#include "QUAVApplication.h"
#include "QUAVToolbox.h"

#include "AppSettings.h"
#include "UnitsSettings.h"
#include "AutoConnectSettings.h"
#include "FlightMapSettings.h"
#include "FlyViewSettings.h"

/// Provides access to all app settings
class SettingsManager : public QUAVTool
{
    Q_OBJECT
    
public:
    SettingsManager(QUAVApplication* app, QUAVToolbox* toolbox);

    Q_PROPERTY(QObject* appSettings                     READ appSettings                    CONSTANT)
    Q_PROPERTY(QObject* unitsSettings                   READ unitsSettings                  CONSTANT)
    Q_PROPERTY(QObject* autoConnectSettings             READ autoConnectSettings            CONSTANT)
    Q_PROPERTY(QObject* flightMapSettings               READ flightMapSettings              CONSTANT)
    Q_PROPERTY(QObject* flyViewSettings                 READ flyViewSettings                CONSTANT)

    // Override from QGCTool
    virtual void setToolbox(QUAVToolbox *toolbox);

    AppSettings*                    appSettings                 (void) { return m_appSettings; }
    UnitsSettings*                  unitsSettings               (void) { return m_unitsSettings; }
    AutoConnectSettings*            autoConnectSettings         (void) { return m_autoConnectSettings; }
    FlightMapSettings*              flightMapSettings           (void) { return m_flightMapSettings; }
    FlyViewSettings*                flyViewSettings             (void) { return m_flyViewSettings; }

private:
    AppSettings*                    m_appSettings;
    UnitsSettings*                  m_unitsSettings;
    AutoConnectSettings*            m_autoConnectSettings;
    FlightMapSettings*              m_flightMapSettings;
    FlyViewSettings*                m_flyViewSettings;
};

#endif
