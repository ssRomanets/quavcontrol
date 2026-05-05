#pragma once

#include <QObject>
#include <QString>
#include <QList>

#include <stddef.h>

#include <mavlink_types.h>
#include <mavlink.h>

class QUAVMAVLink : public QObject
{
    Q_OBJECT

public:
    // Creating an instance of QGCMAVLink is only meant to be used for the Qml Singleton
    QUAVMAVLink(QObject* parent = nullptr);

    typedef int FirmwareClass_t;
    static constexpr FirmwareClass_t FirmwareClassPX4       = MAV_AUTOPILOT_PX4;
    static constexpr FirmwareClass_t FirmwareClassArduPilot = MAV_AUTOPILOT_ARDUPILOTMEGA;
    static constexpr FirmwareClass_t FirmwareClassGeneric   = MAV_AUTOPILOT_GENERIC;

    typedef int VehicleClass_t;
    static constexpr VehicleClass_t VehicleClassAirship    = MAV_TYPE_AIRSHIP;
    static constexpr VehicleClass_t VehicleClassFixedWing  = MAV_TYPE_FIXED_WING;
    static constexpr VehicleClass_t VehicleClassRoverBoat  = MAV_TYPE_GROUND_ROVER;
    static constexpr VehicleClass_t VehicleClassSub        = MAV_TYPE_SUBMARINE;
    static constexpr VehicleClass_t VehicleClassMultiRotor = MAV_TYPE_QUADROTOR;
    static constexpr VehicleClass_t VehicleClassVTOL       = MAV_TYPE_VTOL_TAILSITTER_QUADROTOR;
    static constexpr VehicleClass_t VehicleClassGeneric    = MAV_TYPE_GENERIC;

    static VehicleClass_t vehicleClass(MAV_TYPE mavType);

    static bool           isRoverBoat (MAV_TYPE mavType);
    static bool           isVTOL      (MAV_TYPE mavType);

    static QString mavResultToString (MAV_RESULT result);
};



