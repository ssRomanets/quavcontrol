#include "Vehicle.h"
#include "StandardModes.h"

static void requestMessageResultHandler(
    void* resultHandlerData, MAV_RESULT result,
    Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
) {
    StandardModes* standardModes = static_cast<StandardModes*>(resultHandlerData);
    standardModes->gotMessage(result, message);
}

StandardModes::StandardModes(QObject* parent, Vehicle* vehicle)
             : QObject(parent)
             , m_vehicle(vehicle)
{
}

void StandardModes::gotMessage(MAV_RESULT result, const mavlink_message_t& message)
{
    m_requestActive = false;
    if (m_wantReset) {
        m_wantReset = false;
        request();
        return;
    }

    if (result == MAV_RESULT_ACCEPTED) {
        mavlink_available_modes_t availableModes;
        mavlink_msg_available_modes_decode(&message, &availableModes);

        bool cannotBeSet = availableModes.properties & MAV_MODE_PROPERTY_NOT_USER_SELECTABLE;
        bool advanced    = availableModes.properties & MAV_MODE_PROPERTY_ADVANCED;

        availableModes.mode_name[sizeof(availableModes.mode_name)-1] = '\0';
        QString name = availableModes.mode_name;

        switch (availableModes.standard_mode) {
            case MAV_STANDARD_MODE_POSITION_HOLD:
            {
                name = "Position";
                break;
            }
            case MAV_STANDARD_MODE_ORBIT:
            {
                name = "Orbit";
                break;
            }
            case MAV_STANDARD_MODE_CRUISE:
            {
                name = "Cruise";
                break;
            }
            case MAV_STANDARD_MODE_ALTITUDE_HOLD:
            {
                name = "Altitude";
                break;
            }
            case MAV_STANDARD_MODE_SAFE_RECOVERY:
            {
                name = "Safe Recovery";
                break;
            }
            case MAV_STANDARD_MODE_MISSION:
            {
                name = "Mission";
                break;
            }
            case MAV_STANDARD_MODE_LAND:
            {
                name = "Land";
                break;
            }
            case MAV_STANDARD_MODE_TAKEOFF:
            {
                name = "Takeoff";
                break;
            }
        }

        if (
            name == "Takeoff" || name == "VTOL Takeoff" ||
            name == "Orbit"   || name == "Land" || name == "Return"
        )
        {
            cannotBeSet = true;
        }

//        qDebug() << "Got mode:" << name << ", idx:"
//                 << availableModes.mode_index  << ", custom_mode" << availableModes.custom_mode;

        m_nextModes[availableModes.custom_mode] = Mode{name, availableModes.standard_mode, advanced, cannotBeSet};

        if (availableModes.mode_index >= availableModes.number_modes) {
//            qDebug()<<"Completed, num modes:"<<m_nextModes.size();
            m_modes = m_nextModes;
            ensureUniqueModeNames();
            m_hasModes = true;
            emit requestCompleted();
        } else {
            requestMode(availableModes.mode_index+1);
        }

    } else {
//        qDebug()<<"Failed to retrieve available modes"<<result;
        emit requestCompleted();
    }

}

QString StandardModes::flightMode(uint32_t custom_mode) const
{
    auto iter = m_modes.find(custom_mode);
    if (iter != m_modes.end()) { return iter->name;}
    return tr("Unknown %2").arg(custom_mode);
}

void StandardModes::request()
{
    if (m_requestActive) {
       // If we are in the middle of waiting for a request, wait for the response first
        m_wantReset = true;
        return;
    }

    m_nextModes.clear();

//    qDebug() << "Requesting available modes";

    // Request one at a time. This could be improved by requesting all, but we can't use Vehicle::requestMessage for that
    StandardModes::requestMode(1);
}

void StandardModes::ensureUniqueModeNames()
{
    // Ensure mode names are unique. This should generally already be the case, but e.g. during development when
    // restarting dynamic modes, it might not be.
    for (auto iter = m_modes.begin(); iter != m_modes.end(); ++iter) {
        int duplicateIdx = 0;
        for (auto iter2 = iter + 1; iter2 != m_modes.end(); ++iter2) {
            if (iter.value().name == iter2.value().name) {
                iter2.value().name += QStringLiteral(" (%1)").arg(duplicateIdx + 1);
            }
        }
    }
}

void StandardModes::requestMode(int modeIndex)
{
    m_requestActive = true;
    m_vehicle->requestMessage(
        requestMessageResultHandler, this,
        MAV_COMP_ID_AUTOPILOT1, MAVLINK_MSG_ID_AVAILABLE_MODES, modeIndex
    );
}

