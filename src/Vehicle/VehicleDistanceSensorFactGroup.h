#pragma once

#include "FactSystem/FactGroup.h"
#include "comm/QUAVMAVLink.h"

class Vehicle;

class VehicleDistanceSensorFactGroup : public FactGroup
{
    Q_OBJECT

public:
    VehicleDistanceSensorFactGroup(QObject* parent = nullptr);

    Q_PROPERTY(Fact* rotationNone   READ rotationNone  CONSTANT)
    Q_PROPERTY(Fact* rotationYaw45  READ rotationYaw45 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw90  READ rotationYaw90 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw135 READ rotationYaw135 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw180 READ rotationYaw180 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw225 READ rotationYaw225 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw270 READ rotationYaw270 CONSTANT)
    Q_PROPERTY(Fact* rotationYaw315 READ rotationYaw315 CONSTANT)

    Fact* rotationNone   () { return &m_rotationNoneFact;   }
    Fact* rotationYaw45  () { return &m_rotationYaw45Fact;  }
    Fact* rotationYaw90  () { return &m_rotationYaw90Fact;  }
    Fact* rotationYaw135 () { return &m_rotationYaw135Fact; }
    Fact* rotationYaw180 () { return &m_rotationYaw180Fact; }
    Fact* rotationYaw225 () { return &m_rotationYaw225Fact; }
    Fact* rotationYaw270 () { return &m_rotationYaw270Fact; }
    Fact* rotationYaw315 () { return &m_rotationYaw315Fact; }

    // Overrides from FactGroup
    virtual void handleMessage(Vehicle* vehicle, mavlink_message_t& message);

    static const char* m_rotationNoneFactName;
    static const char* m_rotationYaw45FactName;
    static const char* m_rotationYaw90FactName;
    static const char* m_rotationYaw135FactName;
    static const char* m_rotationYaw180FactName;
    static const char* m_rotationYaw225FactName;
    static const char* m_rotationYaw270FactName;
    static const char* m_rotationYaw315FactName;

private:
    Fact m_rotationNoneFact;
    Fact m_rotationYaw45Fact;
    Fact m_rotationYaw90Fact;
    Fact m_rotationYaw135Fact;
    Fact m_rotationYaw180Fact;
    Fact m_rotationYaw225Fact;
    Fact m_rotationYaw270Fact;
    Fact m_rotationYaw315Fact;

};









