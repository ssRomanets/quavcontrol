#pragma once

#include <QObject>

#include "QUAVApplication.h"
#include "QUAVToolbox.h"

/// Joystick Manager
class JoystickManager : public QUAVTool
{
    Q_OBJECT

public:
     JoystickManager(QUAVApplication* app, QUAVToolbox* toolbox);
     ~JoystickManager();

     // Override from QUAVTool
     virtual void setToolbox(QUAVToolbox* toolbox);
};
