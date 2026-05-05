#include "VehicleDistanceSensorFactGroup.h"
#include "Vehicle.h"

const char* VehicleDistanceSensorFactGroup::m_rotationNoneFactName   = "rotationNode";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw45FactName  = "rotationYaw45";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw90FactName  = "rotationYaw90";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw135FactName = "rotationYaw135";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw180FactName = "rotationYaw180";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw225FactName = "rotationYaw225";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw270FactName = "rotationYaw270";
const char* VehicleDistanceSensorFactGroup::m_rotationYaw315FactName = "rotationYaw315";

VehicleDistanceSensorFactGroup::VehicleDistanceSensorFactGroup(QObject* parent)
    : FactGroup(1000, ":/json/Vehicle/DistanceSensorFact.json", parent)
    , m_rotationNoneFact (0, m_rotationNoneFactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw45Fact(0, m_rotationYaw45FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw90Fact(0, m_rotationYaw90FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw135Fact(0, m_rotationYaw135FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw180Fact(0, m_rotationYaw180FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw225Fact(0, m_rotationYaw225FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw270Fact(0, m_rotationYaw270FactName, FactMetaData::valueTypeDouble)
    , m_rotationYaw315Fact(0, m_rotationYaw315FactName, FactMetaData::valueTypeDouble)
{
    m_addFact(&m_rotationNoneFact, m_rotationNoneFactName);
    m_addFact(&m_rotationYaw45Fact, m_rotationYaw45FactName);
    m_addFact(&m_rotationYaw90Fact, m_rotationYaw90FactName);
    m_addFact(&m_rotationYaw135Fact, m_rotationYaw135FactName);
    m_addFact(&m_rotationYaw180Fact, m_rotationYaw180FactName);
    m_addFact(&m_rotationYaw225Fact, m_rotationYaw225FactName);
    m_addFact(&m_rotationYaw270Fact, m_rotationYaw270FactName);
    m_addFact(&m_rotationYaw315Fact, m_rotationYaw315FactName);
}

void VehicleDistanceSensorFactGroup::handleMessage(Vehicle* vehicle, mavlink_message_t& message) {
    m_setTelemetryAvailable(true);
}






