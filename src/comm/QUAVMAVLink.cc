#include "QUAVMAVLink.h"

#include <QtGlobal>
#include <QDebug>

constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassAirship   ;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassFixedWing ;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassRoverBoat ;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassSub       ;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassMultiRotor;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassVTOL      ;
constexpr QUAVMAVLink::VehicleClass_t QUAVMAVLink::VehicleClassGeneric   ;

QUAVMAVLink::QUAVMAVLink(QObject* parent): QObject(parent) {}

bool QUAVMAVLink::isRoverBoat(MAV_TYPE mavType)
{
    return vehicleClass(mavType) == VehicleClassRoverBoat;
}

bool QUAVMAVLink::isVTOL (MAV_TYPE mavType)
{
    return vehicleClass(mavType) == VehicleClassVTOL;
}

QUAVMAVLink::VehicleClass_t QUAVMAVLink::vehicleClass(MAV_TYPE mavType)
{
    switch (mavType) {
    case MAV_TYPE_GROUND_ROVER:
    case MAV_TYPE_SURFACE_BOAT:
        return VehicleClassRoverBoat;
    case MAV_TYPE_SUBMARINE:
        return VehicleClassSub;
    case MAV_TYPE_QUADROTOR:
    case MAV_TYPE_COAXIAL:
    case MAV_TYPE_HELICOPTER:
    case MAV_TYPE_HEXAROTOR:
    case MAV_TYPE_OCTOROTOR:
    case MAV_TYPE_TRICOPTER:
        return VehicleClassMultiRotor;
    case MAV_TYPE_VTOL_TAILSITTER_DUOROTOR:
    case MAV_TYPE_VTOL_TAILSITTER_QUADROTOR:
    case MAV_TYPE_VTOL_TILTROTOR:
    case MAV_TYPE_VTOL_FIXEDROTOR:
    case MAV_TYPE_VTOL_TAILSITTER:
    case MAV_TYPE_VTOL_TILTWING:
    case MAV_TYPE_VTOL_RESERVED5:
        return VehicleClassVTOL;
    case MAV_TYPE_FIXED_WING:
        return VehicleClassFixedWing;
    case MAV_TYPE_AIRSHIP:
        return VehicleClassAirship;
    default:
        return VehicleClassGeneric;
    }
}

QString QUAVMAVLink::mavResultToString(MAV_RESULT result)
{
    switch (result) {
        case MAV_RESULT_ACCEPTED:
            return QStringLiteral("MAV_RESULT_ACCEPTED");
        case MAV_RESULT_TEMPORARILY_REJECTED:
            return QStringLiteral("MAV_RESULT_TEMPORARILY_REJECTED");
        case MAV_RESULT_DENIED:
            return QStringLiteral("MAV_RESULT_DENIED");
        case MAV_RESULT_UNSUPPORTED:
            return QStringLiteral("MAV_RESULT_UNSUPPORTED");
        case MAV_RESULT_FAILED:
            return QStringLiteral("MAV_RESULT_FAILED");
        case MAV_RESULT_IN_PROGRESS:
            return QStringLiteral("MAV_RESULT_IN_PROGRESS");
        default:
            return QStringLiteral("MAV_RESULT unknown %1").arg(result);
    }
}



