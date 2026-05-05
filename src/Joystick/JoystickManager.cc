#include "JoystickManager.h"
#include <QQmlEngine>

JoystickManager::JoystickManager(QUAVApplication* app, QUAVToolbox* toolbox)
               : QUAVTool(app, toolbox)
{
}

JoystickManager::~JoystickManager() {}

void JoystickManager::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}
