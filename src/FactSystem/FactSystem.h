#pragma once

#include <QObject>
#include "QUAVApplication.h"
#include "QUAVToolbox.h"

class FactSystem : public QUAVTool
{
    Q_OBJECT

public:
    FactSystem(QUAVApplication* app, QUAVToolbox* toolbox);

    // Override from QUAVTool
    virtual void setToolbox(QUAVToolbox* toolbox);

    static const int defaultComponentId = -1;
};
