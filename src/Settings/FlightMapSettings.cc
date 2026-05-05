#include "QUAVApplication.h"
#include "FlightMapSettings.h"
#include "QUAVMapEngine.h"
#include "AppSettings.h"
#include "SettingsManager.h"

DECLARE_SETTINGGROUP(FlightMap, "FlightMap")
{
    qmlRegisterUncreatableType<FlightMapSettings>("QUAVControl.SettingsManager", 1, 0, "FlightMapSettings", "Reference only");
}

DECLARE_SETTINGSFACT(FlightMapSettings, mapProvider)
DECLARE_SETTINGSFACT(FlightMapSettings, mapType)
