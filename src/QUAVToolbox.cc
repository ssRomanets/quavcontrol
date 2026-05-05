#include "comm/LinkManager.h"
#include "FirmwarePluginManager.h"
#include "Joystick/JoystickManager.h"
#include "comm/MAVLinkProtocol.h"
#include "QUAVToolbox.h"
#include "QUAVCorePlugin.h"
#include "PositionManager.h"
#include "Vehicle/MultiVehicleManager.h"
#include "VideoManager/VideoManager.h"
#include "SettingsManager.h"
#include "QUAVApplication.h"

QUAVToolbox::QUAVToolbox(QUAVApplication* app)
{
    // SettingsManager must be first so settings are available to any subsequent tools
    m_settingsManager        = new SettingsManager           (app, this);

    m_firmwarePluginManager = new FirmwarePluginManager      (app, this);
    m_joystickManager       = new JoystickManager            (app, this);

    //-- Scan and load plugins
    m_scanAndLoadPlugins(app);
    m_linkManager         = new LinkManager        (app, this);
    m_mavlinkProtocol     = new MAVLinkProtocol    (app, this);
    m_multiVehicleManager = new MultiVehicleManager(app, this);
    m_quavPositionManager = new QUAVPositionManager(app, this);
    m_videoManager        = new VideoManager       (app, this);
}

void QUAVToolbox::setChildToolboxes(void)
{
    // SettingsManager must be first so settings are available to any subsequent tools
    m_settingsManager->setToolbox(this);
    m_corePlugin->setToolbox(this);
    m_firmwarePluginManager->setToolbox(this);
    m_joystickManager->setToolbox(this);
    m_linkManager->setToolbox(this);
    m_mavlinkProtocol->setToolbox(this);
    m_videoManager->setToolbox(this);
    m_multiVehicleManager->setToolbox(this);
    m_quavPositionManager->setToolbox(this);
}

void QUAVToolbox::m_scanAndLoadPlugins(QUAVApplication* app)
{
    //-- No plugins found, use default instance
    m_corePlugin = new QUAVCorePlugin(app, this);
}

QUAVTool::QUAVTool(QUAVApplication* app, QUAVToolbox* toolbox)
    : QObject(toolbox)
    , m_app(app)
    , m_toolbox(nullptr)
{
}

void QUAVTool::setToolbox(QUAVToolbox* toolbox)
{
    m_toolbox = toolbox;
}
