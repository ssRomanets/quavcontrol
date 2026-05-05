#include "MultiVehicleManager.h"
#include "VehicleLinkManager.h"
#include "QUAVApplication.h"
#include "QUAVCorePlugin.h"
#include "QUAVOptions.h"
#include "FactSystem/ParameterManager.h"

#include <QQmlEngine>

#include <iostream>

MultiVehicleManager::MultiVehicleManager(QUAVApplication* app, QUAVToolbox* toolbox)
                   : QUAVTool(app, toolbox)
                   , m_activeVehicle(nullptr)
                   , m_firmwarePluginManager(nullptr)
                   , m_joystickManager(nullptr)
                   , m_mavlinkProtocol(nullptr)

{
}

void MultiVehicleManager::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    m_firmwarePluginManager = m_toolbox->firmwarePluginManager();
    m_joystickManager       = m_toolbox->joystickManager();
    m_mavlinkProtocol       = m_toolbox->mavlinkProtocol();

    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<MultiVehicleManager>("QUAVControl.MultiVehicleManager", 1, 0, "MultiVehicleManager", "Reference only");

    connect(m_mavlinkProtocol, &MAVLinkProtocol::vehicleHeartbeatInfo, this, &MultiVehicleManager::m_vehicleHeartbeatInfo);
}

void MultiVehicleManager::m_vehicleHeartbeatInfo(
    LinkInterface* link, int vehicleId, int componentId, int vehicleFirmwareType, int vehicleType
)
{
    // Special case PX4 Flow since depending on firmware it can have different settings. We force to the PX4 Firmware settings.
    if (link->isPX4Flow()) {
        vehicleId           = 81;
        componentId         = 50;
        vehicleFirmwareType = MAV_AUTOPILOT_GENERIC;
        vehicleType         = 0;
    }

    if (componentId != MAV_COMP_ID_AUTOPILOT1) { if (vehicleId != 81 || componentId != 50) { return; } }

    if (m_vehicles.count() > 0 && !quavApp()->toolbox()->corePlugin()->options()->multiVehicleEnabled()) {return;}

    if (m_ignoreVehicleIds.contains(vehicleId) || getVehicleById(vehicleId) || vehicleId == 0) {   return ; }

    switch (vehicleType) {
        case MAV_TYPE_GCS:
        case MAV_TYPE_ONBOARD_CONTROLLER:
        case MAV_TYPE_GIMBAL:
        case MAV_TYPE_ADSB:  return;
        default: break;
    }

    Vehicle* vehicle = new Vehicle(
        link, vehicleId, componentId, (MAV_AUTOPILOT)vehicleFirmwareType, (MAV_TYPE)vehicleType, m_firmwarePluginManager, m_joystickManager
    );
    connect(vehicle->vehicleLinkManager(), &VehicleLinkManager::allLinksRemoved, this, &MultiVehicleManager::m_deleteVehiclePhase1);

    m_vehicles.append(vehicle);

    if (m_vehicles.count() > 1) {
        quavApp()->showAppMessage(tr("Connected to Vehicle %1").arg(vehicleId));
    } else {
        setActiveVehicle(vehicle);
    }
}

void MultiVehicleManager::setActiveVehicle(Vehicle* vehicle)
{
//    qDebug()<<"setActiveVehicle"<<vehicle;

    if (vehicle != m_activeVehicle) {
        if (m_activeVehicle) {
            // The sequence of signals is very important in order to not leave Qml elements connected
            // to a non-existent vehicle.

            // First we must signal that there is no active vehicle available. This will disconnect
            // any existing ui from the currently active vehicle.
            m_activeVehicleAvailable = false;
            m_parameterReadyVehicleAvailable = false;
            emit activeVehicleAvailableChanged(false);
            emit parameterReadyVehicleAvailableChanged(false);
        }

        m_vehicleBeingSetActive = vehicle;
        QTimer::singleShot(20, this, &MultiVehicleManager::m_setActiveVehiclePhase2);
    }
}

void MultiVehicleManager::m_deleteVehiclePhase1    (Vehicle* vehicle)
{
//    qDebug() << "m_deleteVehiclePhase1" << vehicle;

    // Remove from map
    bool found = false;
    for (int i=0; i < m_vehicles.count(); i++) {
        if (m_vehicles[i] == vehicle) {
            m_vehicles.removeAt(i);
            found = true;
            break;
        }
    }

    if (!found) {
        qWarning()<<"Vehicle not found in map!";
    }
}

void MultiVehicleManager::m_setActiveVehiclePhase2 (void)
{
    // Now we signal the new active vehicle
    m_activeVehicle = m_vehicleBeingSetActive;
    emit activeVehicleChanged(m_activeVehicle);

    // And finally vehicle availability
    if (m_activeVehicle) {
        m_activeVehicleAvailable = true;
        emit activeVehicleAvailableChanged(true);

        if (m_activeVehicle->parameterManager()->parametersReady()) {
            m_parameterReadyVehicleAvailable = true;
            emit parameterReadyVehicleAvailableChanged(true);
        }
    }
}

Vehicle* MultiVehicleManager::getVehicleById(int vehicleId)
{
    for (int i = 0; i < m_vehicles.count(); i++)
    {
        Vehicle* vehicle = qobject_cast<Vehicle*>(m_vehicles[i]);
        if (vehicle->id() == vehicleId) {return vehicle; }
    }
    return nullptr;
}

