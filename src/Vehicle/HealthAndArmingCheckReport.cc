#include "HealthAndArmingCheckReport.h"
#include "comm/QUAVMAVLink.h"

#include <libevents/libs/cpp/generated/events_generated.h>

HealthAndArmingCheckReport::HealthAndArmingCheckReport(){}

HealthAndArmingCheckReport::~HealthAndArmingCheckReport(){}

void HealthAndArmingCheckReport::update(uint8_t compid, const events::HealthAndArmingChecks::Results& results, int flightModeGroup)
{    
    if (compid != MAV_COMP_ID_AUTOPILOT1) {
        // only autopilot supported atm
        return;
    }

    if (flightModeGroup == -1) {
        qWarning()<<"Flight mode group not set";
        return;
    }

    qDebug()<<"m_supported = true;";

    m_supported = true;

    emit updated();
}
