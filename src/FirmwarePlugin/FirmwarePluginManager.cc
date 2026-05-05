#include "FirmwarePluginManager.h"

FirmwarePluginManager::FirmwarePluginManager(QUAVApplication* app, QUAVToolbox* toolbox)
                     : QUAVTool(app, toolbox)
                     , m_genericFirmwarePlugin(nullptr)
{
}

FirmwarePluginManager::~FirmwarePluginManager()
{
}

FirmwarePlugin* FirmwarePluginManager::firmwarePluginForAutopilot(MAV_AUTOPILOT firmwareType, MAV_TYPE vehicleType)
{
    FirmwarePluginFactory* factory  = m_findPluginFactory(firmwareType);
    FirmwarePlugin*        plugin   = nullptr;

    if (factory) {plugin = factory->firmwarePluginForAutopilot(firmwareType, vehicleType);}

    if (!plugin) {
        // Default plugin fallback
        if (!m_genericFirmwarePlugin) {m_genericFirmwarePlugin = new FirmwarePlugin;}
        plugin = m_genericFirmwarePlugin;
    }

    return plugin;
}

FirmwarePluginFactory* FirmwarePluginManager::m_findPluginFactory(QUAVMAVLink::FirmwareClass_t firmwareClass)
{
    QList<FirmwarePluginFactory*> factoryList = FirmwarePluginFactoryRegister::instance()->pluginFactories();

    // Find the plugin which supports this vehicle
    for (int i=0; i < factoryList.count(); i++) {
        FirmwarePluginFactory* factory = factoryList[i];
        if (factory->supportedFirmwareClasses().contains(firmwareClass)) { return factory;}
    }
    return nullptr;
}


