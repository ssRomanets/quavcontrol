#ifndef MULTIVEHICLEMANAGER_H
#define MULTIVEHICLEMANAGER_H

#include <QTimer>

#include "Vehicle.h"
#include "comm/MAVLinkProtocol.h"
#include "FirmwarePluginManager.h"
#include "Joystick/JoystickManager.h"
#include "QmlObjectListModel.h"

#include "QUAVApplication.h"
#include "QUAVToolbox.h"

class MultiVehicleManager : public QUAVTool
{
    Q_OBJECT

public:
    MultiVehicleManager(QUAVApplication* app, QUAVToolbox* toolbox);

    Q_PROPERTY(bool                activeVehicleAvailable         READ activeVehicleAvailable         NOTIFY activeVehicleAvailableChanged)
    Q_PROPERTY(bool                parameterReadyVehicleAvailable READ parameterReadyVehicleAvailable NOTIFY parameterReadyVehicleAvailableChanged)
    Q_PROPERTY(Vehicle*            activeVehicle                  READ activeVehicle                  WRITE setActiveVehicle NOTIFY activeVehicleChanged)
    Q_PROPERTY(QmlObjectListModel* vehicles                       READ vehicles                       CONSTANT)

    //Methods
    Q_INVOKABLE Vehicle* getVehicleById(int vehicleId);

    // Property accessors

    bool activeVehicleAvailable        (void) const {return m_activeVehicleAvailable;}
    bool parameterReadyVehicleAvailable(void) const {return m_parameterReadyVehicleAvailable;}

    Vehicle* activeVehicle(void) { return m_activeVehicle; }
    void setActiveVehicle(Vehicle* vehicle);

    QmlObjectListModel* vehicles(void) { return &m_vehicles;}

    // Override from QUAVTool
    virtual void setToolbox(QUAVToolbox* toolbox);

signals:
    void activeVehicleAvailableChanged        (bool activeVehicleAvailable);
    void parameterReadyVehicleAvailableChanged(bool parameterReadyVehicleAvailable);

    void activeVehicleChanged          (Vehicle* activeVehicle);

private slots:
    void m_deleteVehiclePhase1    (Vehicle* vehicle);
    void m_setActiveVehiclePhase2 (void);
    void m_vehicleHeartbeatInfo   (LinkInterface* link, int vehivleId, int componentId, int vehicleFirmwareType, int vehicleType);

private:
    bool     m_activeVehicleAvailable;
    bool     m_parameterReadyVehicleAvailable;
    Vehicle* m_activeVehicle;

    Vehicle* m_vehicleBeingSetActive;

    QList<int>             m_ignoreVehicleIds;
    QmlObjectListModel     m_vehicles;

    FirmwarePluginManager* m_firmwarePluginManager;
    JoystickManager*       m_joystickManager;
    MAVLinkProtocol*       m_mavlinkProtocol;
};

#endif // MULTIVEHICLEMANAGER_H
