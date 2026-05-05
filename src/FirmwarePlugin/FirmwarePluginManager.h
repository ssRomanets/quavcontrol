#pragma once

#include <QObject>

#include "FirmwarePlugin.h"
#include "QUAVApplication.h"
#include "QUAVToolbox.h"

class FirmwarePluginManager : public QUAVTool
{
    Q_OBJECT

public:
    FirmwarePluginManager(QUAVApplication* app, QUAVToolbox* toolbox);
    ~FirmwarePluginManager();

    /// Returns appropriate plugin for autopilot type.
    ///     @param firmwareType Type of firmwware to return plugin for.
    ///     @param vehicleType Vehicle type to return plugin for.
    /// @return Singleton FirmwarePlugin instance for the specified MAV_AUTOPILOT.
    FirmwarePlugin* firmwarePluginForAutopilot(MAV_AUTOPILOT firmwareType, MAV_TYPE vehicleType);

private:
    FirmwarePluginFactory* m_findPluginFactory(QUAVMAVLink::FirmwareClass_t firmwareClass);
    FirmwarePlugin*        m_genericFirmwarePlugin;
};
