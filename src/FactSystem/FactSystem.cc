#include "FactSystem.h"

FactSystem::FactSystem(QUAVApplication* app, QUAVToolbox* toolbox): QUAVTool(app, toolbox)
{
}

void FactSystem::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);
}
