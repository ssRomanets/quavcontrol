#include <QTime>
#include <QDateTime>
#include <QLocale>
#include <QQuaternion>

#include <Eigen/Eigen>

#include "QUAV.h"
#include "Vehicle.h"
#include "FactSystem/ParameterManager.h"
#include "FactSystem/FactSystem.h"
#include "FactSystem/FactGroup.h"
#include "QUAVApplication.h"

#include "ComponentInformationManager.h"
#include "InitialConnectStateMachine.h"

#include <iostream>

const char* Vehicle::m_zFactName              = "z";
const char* Vehicle::m_vzFactName             = "vz";

const char* Vehicle::m_rollFactName           = "roll";
const char* Vehicle::m_pitchFactName          = "pitch";
const char* Vehicle::m_headingFactName        = "heading";
const char* Vehicle::m_rollRateFactName       = "rollRate";
const char* Vehicle::m_pitchRateFactName      = "pitchRate";
const char* Vehicle::m_yawRateFactName        = "yawRate";
const char* Vehicle::m_airSpeedFactName       = "airSpeed";
const char* Vehicle::m_groundSpeedFactName    = "groundSpeed";
const char* Vehicle::m_climbRateFactName      = "climbRate";
const char* Vehicle::m_altitudeTuningFactName = "altitudeTuning";
const char* Vehicle::m_distanceToHomeFactName = "distanceToHome";
const char* Vehicle::m_timeToHomeFactName     = "timeToHome";
const char* Vehicle::m_throttlePctFactName    = "throttlePct";

const char* Vehicle::m_distanceSensorFactGroupName = "distamceSensor";

Vehicle::Vehicle(
        LinkInterface*         link,
        int                    vehicleId,
        int                    defaultComponentId,
        MAV_AUTOPILOT          firmwareType,
        MAV_TYPE               vehicleType,
        FirmwarePluginManager* firmwarePluginManager,
        JoystickManager*       joystickManager
)
       : FactGroup                        (m_vehicleUIUpdateRateMSecs, ":/json/Vehicle/VehicleFact.json")
       , m_id                             (vehicleId)
       , m_defaultComponentId             (defaultComponentId)
       , m_firmwareType                   (firmwareType)
       , m_vehicleType                    (vehicleType)
       , m_toolbox                        (quavApp()->toolbox())
       , m_mavlinkProtocolRequestComplete (true)
       , m_maxProtoVersion                (200)
       , m_capabilityBitsKnown            (true)
       , m_capabilityBits                 (MAV_PROTOCOL_CAPABILITY_MISSION_FENCE | MAV_PROTOCOL_CAPABILITY_MISSION_RALLY)
       , m_firmwarePluginManager          (firmwarePluginManager)
       , m_joystickManager                (joystickManager)
       , m_zFact                          (0, m_zFactName,              FactMetaData::valueTypeDouble)
       , m_vzFact                         (0, m_vzFactName,             FactMetaData::valueTypeDouble)
       , m_rollFact                       (0, m_rollFactName,           FactMetaData::valueTypeDouble)
       , m_pitchFact                      (0, m_pitchFactName,          FactMetaData::valueTypeDouble)
       , m_headingFact                    (0, m_headingFactName,        FactMetaData::valueTypeDouble)
       , m_rollRateFact                   (0, m_rollRateFactName,       FactMetaData::valueTypeDouble)
       , m_pitchRateFact                  (0, m_pitchRateFactName,      FactMetaData::valueTypeDouble)
       , m_yawRateFact                    (0, m_yawRateFactName,        FactMetaData::valueTypeDouble)
       , m_groundSpeedFact                (0, m_groundSpeedFactName,    FactMetaData::valueTypeDouble)
       , m_airSpeedFact                   (0, m_airSpeedFactName,       FactMetaData::valueTypeDouble)
       , m_climbRateFact                  (0, m_climbRateFactName,      FactMetaData::valueTypeDouble)
       , m_altitudeTuningFact             (0, m_altitudeTuningFactName, FactMetaData::valueTypeDouble)
       , m_distanceToHomeFact             (0, m_distanceToHomeFactName, FactMetaData::valueTypeDouble)
       , m_timeToHomeFact                 (0, m_timeToHomeFactName,     FactMetaData::valueTypeDouble)
       , m_throttlePctFact                (0, m_throttlePctFactName,    FactMetaData::valueTypeDouble)
       , m_distanceSensorFactGroup        (this)
{
    m_mavlink = m_toolbox->mavlinkProtocol();
//    qDebug()<<"Link started with Mavlibk "<<(m_mavlink->getCurrentVersion() >= 200 ? "V2" : "V1");

    connect(m_mavlink, &MAVLinkProtocol::messageReceived, this, &Vehicle::m_mavlinkMessageReceived);

    m_commonInit();

    m_vehicleLinkManager->m_addLink(link);

    // MAV_TYPE_GENERIC is used by unit test for creating a vehicle which doesn't do the connect sequence. This
    // way we can test the methods that are used within the connect sequence.
    if (!quavApp()->runningUnitTests() || m_vehicleType != MAV_TYPE_GENERIC) {
        m_initialConnectStateMachine->start();
    }
}

Vehicle::~Vehicle(){}

void Vehicle::m_commonInit()
{
    m_firmwarePlugin   = m_firmwarePluginManager->firmwarePluginForAutopilot(m_firmwareType, m_vehicleType);

    m_standardModes               = new StandardModes               (this, this);
    m_componentInformationManager = new ComponentInformationManager (this);
    m_initialConnectStateMachine  = new InitialConnectStateMachine  (this);
    m_ftpManager                  = new FTPManager                  (this);
    m_vehicleLinkManager          = new VehicleLinkManager          (this);

    m_parameterManager = new ParameterManager(this);
    m_addFact(&m_zFact,               m_zFactName);
    m_addFact(&m_vzFact,              m_vzFactName);
    m_addFact(&m_rollFact,            m_rollFactName);
    m_addFact(&m_pitchFact,           m_pitchFactName);
    m_addFact(&m_headingFact,         m_headingFactName);
    m_addFact(&m_rollRateFact,        m_rollRateFactName);
    m_addFact(&m_pitchRateFact,       m_pitchRateFactName);
    m_addFact(&m_yawRateFact,         m_yawRateFactName);
    m_addFact(&m_groundSpeedFact,     m_groundSpeedFactName);
    m_addFact(&m_airSpeedFact,        m_airSpeedFactName);
    m_addFact(&m_climbRateFact,       m_climbRateFactName);
    m_addFact(&m_altitudeTuningFact,  m_altitudeTuningFactName);
    m_addFact(&m_distanceToHomeFact,  m_distanceToHomeFactName);
    m_addFact(&m_timeToHomeFact,      m_timeToHomeFactName);
    m_addFact(&m_throttlePctFact,     m_throttlePctFactName);

    m_addFactGroup(&m_distanceSensorFactGroup, m_distanceSensorFactGroupName);
}

void Vehicle::m_mavlinkMessageReceived(LinkInterface* link, mavlink_message_t message)
{
    if (!m_heardFrom) {
        if (message.msgid == MAVLINK_MSG_ID_HEARTBEAT) {
            m_heardFrom = true;
            m_compID = message.compid;
        }
    }

    m_waitForMavlinkMessageMessageReceived(message);

    // Let the fact groups take a whack at the mavlink traffic
    for (FactGroup* factGroup : factGroups()) {
        factGroup->handleMessage(this, message);
    }

    switch (message.msgid) {
        case MAVLINK_MSG_ID_HEARTBEAT:
        {
            m_handleHeartbeat(message);
            break;
        }

        case MAVLINK_MSG_ID_SYS_STATUS:
        {
            m_handleSysStatus(message);
            break;
        }

        case MAVLINK_MSG_ID_EXTENDED_SYS_STATE:
        {
            m_handleExtendedSysState(message);
            break;
        }
        case MAVLINK_MSG_ID_COMMAND_ACK:
        {
            m_handleCommandAck(message);
            break;
        }
        case MAVLINK_MSG_ID_VFR_HUD:
        {
            m_handleVfrHud(message);
            break;
        }

        case MAVLINK_MSG_ID_ATTITUDE:
        {
            m_handleAttitude(message);
            break;
        }

        case MAVLINK_MSG_ID_ATTITUDE_QUATERNION:
        {
            m_handleAttitudeQuaternion(message);
            break;
        }

        case MAVLINK_MSG_ID_LOCAL_POSITION_NED:
        {
            m_handleLocalPositionNed(message);
            break;
        }

        case MAVLINK_MSG_ID_EVENT:
        case MAVLINK_MSG_ID_CURRENT_EVENT_SEQUENCE:
        case MAVLINK_MSG_ID_RESPONSE_EVENT_ERROR:
        {
            qDebug()<<"message.msgid MAVLINK_MSG_ID_EVENT"<<" "<<message.msgid<<" "<<MAVLINK_MSG_ID_EVENT;
            qDebug()<<"message.msgid MAVLINK_MSG_ID_CURRENT_EVENT_SEQUENCE"<<" "<<message.msgid<<" "<<MAVLINK_MSG_ID_CURRENT_EVENT_SEQUENCE;
            qDebug()<<"message.msgid MAVLINK_MSG_ID_RESPONSE_EVENT_ERROR"<<" "<<message.msgid<<" "<<MAVLINK_MSG_ID_RESPONSE_EVENT_ERROR;

            m_eventHandler(message.compid).handleEvents(message);
            break;
        }
    }
}

void Vehicle::m_updateArmed(bool armed) { }

bool Vehicle::m_apmArmingNotRequired()
{
    QString armingRequireParam("ARMING_REQUIRE");
    return m_parameterManager->parameterExists(FactSystem::defaultComponentId, armingRequireParam) &&
           m_parameterManager->getParameter(FactSystem::defaultComponentId, armingRequireParam)->rawValue().toInt() == 0;
}

void Vehicle::m_handleEvent(uint8_t comp_id, std::unique_ptr<events::parser::ParsedEvent> event){

}

EventHandler& Vehicle::m_eventHandler(uint8_t compid)
{
//    qDebug()<<"EventHandler& Vehicle::m_eventHandler(uint8_t compid)"<<" "<<"compid"<<" "<<compid<<" "
//                                                                    <<"m_events.size()"<<" "<<m_events.size();
    auto eventData = m_events.find(compid);
    if (eventData == m_events.end()) {
//        qDebug()<<"eventData == m_events.end()";

        // add new component
        auto sendRequestEventMessageCB = [this](const mavlink_request_event_t& msg) {
            SharedLinkInterfacePtr sharedLink = vehicleLinkManager()->primaryLink().lock();
            if (sharedLink) {
                mavlink_message_t message;
                mavlink_msg_request_event_encode_chan(
                    m_mavlink->getSystemId(),
                    m_mavlink->getComponentId(),
                    sharedLink->mavlinkChannel(),
                    &message,
                    &msg
                );
            }
        };

        QString profile = "dev";

        QSharedPointer<EventHandler> eventHandler{
            new EventHandler(
                this, profile, std::bind(&Vehicle::m_handleEvent, this, compid, std::placeholders::_1),
                sendRequestEventMessageCB, m_mavlink->getSystemId(), m_mavlink->getComponentId(), m_id, compid
            )
        };
//        qDebug()<<"QSharedPointer<EventHandler> eventHandler";
        eventData = m_events.insert(compid, eventHandler);

//        qDebug()<<"eventData = m_events.insert(compid, eventHandler);";

        // connect health and arming check updates
        connect(eventHandler.data(), &EventHandler::healthAndArmingChecksUpdated, this, [compid, this](){
            const QSharedPointer<EventHandler>& eventHandler = m_events[compid];
            m_healthAndArmingCheckReport.update(
                compid,
                eventHandler->healthAndArmingCheckResults(),
                eventHandler->getModeGroup(m_has_custom_mode_user_intention ? m_custom_mode_user_intention : m_custom_mode)
            );
        });

        connect(this, &Vehicle::flightModeChanged, this, [compid, this]() {
            const QSharedPointer<EventHandler>& eventHandler = m_events[compid];
            if (eventHandler->healthAndArmingCheckResultsValid()) {
                m_healthAndArmingCheckReport.update(
                    compid,
                    eventHandler->healthAndArmingCheckResults(),
                    eventHandler->getModeGroup(m_has_custom_mode_user_intention ? m_custom_mode_user_intention : m_custom_mode)
                );
            }
        });
    }
    return *eventData->data();
}

void Vehicle::m_handleHeartbeat (mavlink_message_t& message)
{
    if (message.compid != m_defaultComponentId) { return; }

    mavlink_heartbeat_t heartbeat;

    mavlink_msg_heartbeat_decode(&message, &heartbeat);

    bool newArmed = heartbeat.base_mode & MAV_MODE_FLAG_DECODE_POSITION_SAFETY;

    // ArduPilot firmare has a strange case when ARMING_REQUIRE=0. This means the vehicle is always armed but the motors are not
    // really powered up until the safety button is pressed. Because of this we can't depend on the heartbeat to tell us the true
    // armed (and dangerous) state. We must instead rely on SYS_STATUS telling us that the motors are enabled.
    if (apmFirmware()) {
        if (!m_apmArmingNotRequired() || !(m_onboardControlSensorsPresent & MAV_SYS_STATUS_SENSOR_MOTOR_OUTPUTS)) {
            // If ARMING_REQUIRE!=0 or we haven't seen motor output status yet we use the hearbeat info for armed
            m_updateArmed(newArmed);
        }
    } else {
        m_updateArmed(newArmed);
    }

    if (heartbeat.base_mode != m_base_mode || heartbeat.custom_mode != m_custom_mode) {
        QString previousFlightMode;
        if (m_base_mode != 0 || m_custom_mode != 0) {
            previousFlightMode = flightMode();
        }
        m_base_mode   = heartbeat.base_mode;
        m_custom_mode = heartbeat.custom_mode;
        if (previousFlightMode != flightMode()) {
            emit flightModeChanged(flightMode());
        }
    }
}

void Vehicle::m_handleSysStatus          (mavlink_message_t& message)
{
    mavlink_sys_status_t sysStatus;
    mavlink_msg_sys_status_decode(&message, &sysStatus);

    m_sysStatussensorInfo.update(sysStatus);

    if (sysStatus.onboard_control_sensors_enabled & MAV_SYS_STATUS_PREARM_CHECK) {
        if (!m_readyToFlyAvailable) {
            m_readyToFlyAvailable = true;
            emit readyToFlyAvailableChanged(true);
        }

        bool newReadyToFly = sysStatus.onboard_control_sensors_health & MAV_SYS_STATUS_PREARM_CHECK;
        if (newReadyToFly != m_readyToFly) {
            m_readyToFly = newReadyToFly;
            emit readyToFlyChanged(m_readyToFly);
        }
    }

    bool newAllSensorsHealthy = (
        sysStatus.onboard_control_sensors_enabled & sysStatus.onboard_control_sensors_health
    ) == sysStatus.onboard_control_sensors_enabled;

    if (newAllSensorsHealthy != m_allSensorsHealthy) {
        m_allSensorsHealthy = newAllSensorsHealthy;
        emit allSensorsHealthyChanged(m_allSensorsHealthy);
    }

    if (m_onboardControlSensorsPresent != sysStatus.onboard_control_sensors_present) {
        m_onboardControlSensorsPresent = sysStatus.onboard_control_sensors_present;
        emit sensorsPresentBitsChanged(m_onboardControlSensorsPresent);
        emit requiresGpsFixChanged();
    }

    if (m_onboardControlSensorsEnabled != sysStatus.onboard_control_sensors_enabled) {
        m_onboardControlSensorsEnabled = sysStatus.onboard_control_sensors_enabled;
        emit sensorsEnabledBitsChanged(m_onboardControlSensorsEnabled);
    }

    if (m_onboardControlSensorsHealth != sysStatus.onboard_control_sensors_health) {
        m_onboardControlSensorsHealth = sysStatus.onboard_control_sensors_health;
        emit sensorsHealthBitsChanged(m_onboardControlSensorsHealth);
    }

    // ArduPilot firmare has a strange case when ARMING_REQUIRE=0. This means the vehicle is always armed but the motors are not
    // really powered up until the safety button is pressed. Because of this we can't depend on the heartbeat to tell us the true
    // armed (and dangerous) state. We must instead rely on SYS_STATUS telling us that the motors are enabled.
    if (apmFirmware() && m_apmArmingNotRequired()) {
        m_updateArmed(m_onboardControlSensorsEnabled & MAV_SYS_STATUS_SENSOR_MOTOR_OUTPUTS);
    }

    uint32_t newSensorsUnhealthy = m_onboardControlSensorsEnabled & ~m_onboardControlSensorsHealth;
    if (newSensorsUnhealthy != m_onboardControlSensorsUnhealthy) {
        m_onboardControlSensorsUnhealthy = newSensorsUnhealthy;
        emit sensorsUnhealthyBitsChanged(m_onboardControlSensorsUnhealthy);
    }
}

void Vehicle::m_handleExtendedSysState  (mavlink_message_t& message)
{
    mavlink_extended_sys_state_t extendedState;
    mavlink_msg_extended_sys_state_decode(&message, &extendedState);

    switch (extendedState.landed_state) {
        case MAV_LANDED_STATE_ON_GROUND:
        {
            m_setFlying(false);
            m_setLanding(false);
            break;
        }
        case MAV_LANDED_STATE_TAKEOFF:
        case MAV_LANDED_STATE_IN_AIR:
        {
            m_setFlying(true);
            m_setLanding(false);
            break;
        }
        case MAV_LANDED_STATE_LANDING:
        {
            m_setFlying(true);
            m_setLanding(true);
            break;
        }
        default: break;
    }

    if (vtol()) {
        bool vtolInFwdFlight = extendedState.vtol_state == MAV_VTOL_STATE_FW;
        if (vtolInFwdFlight != m_vtolInFwdFlight) {
            m_vtolInFwdFlight = vtolInFwdFlight;
            emit vtolInFwdFlightChanged(vtolInFwdFlight);
        }
    }
}

void Vehicle::m_handleVfrHud             (mavlink_message_t& message)
{
    mavlink_vfr_hud_t vfrHud;
    mavlink_msg_vfr_hud_decode(&message, &vfrHud);

    m_airSpeedFact.setRawValue(qIsNaN(vfrHud.airspeed) ? 0 : vfrHud.airspeed);
    m_groundSpeedFact.setRawValue(qIsNaN(vfrHud.groundspeed) ? 0 : vfrHud.groundspeed);
    m_climbRateFact.setRawValue(qIsNaN(vfrHud.climb) ? 0 : vfrHud.climb);
    m_throttlePctFact.setRawValue(static_cast<int16_t>(vfrHud.throttle));

    if (qIsNaN(m_altitudeTuningOffset)) { m_altitudeTuningOffset = vfrHud.alt; }
    m_altitudeTuningFact.setRawValue(vfrHud.alt - m_altitudeTuningOffset);

    if (!qIsNaN(vfrHud.groundspeed) && !qIsNaN(m_distanceToHomeFact.cookedValue().toDouble())) {
        m_timeToHomeFact.setRawValue(m_distanceToHomeFact.cookedValue().toDouble() / vfrHud.groundspeed);
    }
}

void Vehicle::m_handleAttitudeWorker (double rollRadians, double pitchRadians, double yawRadians)
{
    double roll, pitch, yaw;

    roll  = QUAV::limitAngleToPMPIf(rollRadians);
    pitch = QUAV::limitAngleToPMPIf(pitchRadians);
    yaw   = QUAV::limitAngleToPMPIf(yawRadians);

    roll  = qRadiansToDegrees(roll);
    pitch = qRadiansToDegrees(pitch);
    yaw   = qRadiansToDegrees(yaw);

    if (yaw < 0.0) { yaw += 360.0;}

    // truncate to integer so widget never displays 360
    yaw = trunc(yaw);

    m_rollFact.setRawValue(roll);
    m_pitchFact.setRawValue(pitch);
    m_headingFact.setRawValue(yaw);
}

void Vehicle::m_handleAttitude (mavlink_message_t& message)
{
    // only accept the attitude message from the vehicle's flight controller
    if (message.sysid != m_id || message.compid != m_compID) { return; }

    if (m_receivingAttitudeQuaternion) {  return; }

    mavlink_attitude_t attitude;
    mavlink_msg_attitude_decode(&message, &attitude);

    m_handleAttitudeWorker(attitude.roll, attitude.pitch, attitude.yaw);
}

void Vehicle::m_handleAttitudeQuaternion (mavlink_message_t& message)
{
    // only accept the attitude message from the vehicle's flight controller
    if (message.sysid != m_id || message.compid != m_compID) { return; }

    m_receivingAttitudeQuaternion = true;

    mavlink_attitude_quaternion_t attitudeQuaternion;
    mavlink_msg_attitude_quaternion_decode(&message, &attitudeQuaternion);

    Eigen::Quaternionf quat(attitudeQuaternion.q1, attitudeQuaternion.q2, attitudeQuaternion.q3, attitudeQuaternion.q4);
    Eigen::Vector3f    rates(attitudeQuaternion.rollspeed, attitudeQuaternion.pitchspeed, attitudeQuaternion.yawspeed);
    Eigen::Quaternionf repr_offset (
        attitudeQuaternion.repr_offset_q[0], attitudeQuaternion.repr_offset_q[1],
        attitudeQuaternion.repr_offset_q[2], attitudeQuaternion.repr_offset_q[3]
    );

    // if repr_offset is valid, rotate attitude and rates
    if (repr_offset.norm() > 0.5f) {
        quat = quat*repr_offset;
        rates = repr_offset*rates;
    }

    float roll, pitch, yaw;
    float q[] = {quat.w(), quat.x(), quat.y(), quat.z()};
    mavlink_quaternion_to_euler(q, &roll, &pitch, &yaw);

    m_handleAttitudeWorker(roll, pitch, yaw);

    rollRate()->setRawValue(qRadiansToDegrees(rates[0]));
    pitchRate()->setRawValue(qRadiansToDegrees(rates[1]));
    yawRate()->setRawValue(qRadiansToDegrees(rates[2]));
}

void Vehicle::m_handleLocalPositionNed   (mavlink_message_t& message)
{
    m_zFact.setRawValue(mavlink_msg_local_position_ned_cov_get_az(&message));
    m_vzFact.setRawValue(mavlink_msg_local_position_ned_cov_get_vz(&message));
}

void Vehicle::m_setCapabilities          (uint64_t capabilityBits)
{
    m_capabilityBits = capabilityBits;
    m_capabilityBitsKnown = true;
    emit capabilitiesKnownChanged(true);
    emit capabilityBitsChanged(m_capabilityBits);

    m_setMaxProtoVersionFromBothSources();
}

void Vehicle::m_setMaxProtoVersion(unsigned version) {
    // Set only once or if we need to reduce the max version
    if (m_maxProtoVersion == 0 || version < m_maxProtoVersion) {
//        qDebug() << "m_setMaxProtoVersion before:after" << m_maxProtoVersion << version;
        m_maxProtoVersion = version;
        emit requestProtocolVersion(m_maxProtoVersion);
    }
}

void Vehicle::m_setMaxProtoVersionFromBothSources()
{
    if (m_mavlinkProtocolRequestComplete && m_capabilityBitsKnown) {
        if (m_mavlinkProtocolRequestMaxProtoVersion != 0) {
//            qDebug()<<"m_setMaxProtoVersionFromBothSources using protocol version message";
            m_setMaxProtoVersion(m_mavlinkProtocolRequestMaxProtoVersion);
        } else {
//            qDebug()<<"m_setMaxProtoVersionFromBothSources using capability bits";
            m_setMaxProtoVersion(capabilityBits() & MAV_PROTOCOL_CAPABILITY_MAVLINK2 ? 200 : 100);
        }
    }
}

void Vehicle::setEventsMetadata(uint8_t compId, const QString& metadataJsonFileName)
{
    qDebug()<<"Vehicle::setEventsMetadata"<<" "<<"compId"<<" "<<"metadataJsonFileName"<<" "<<metadataJsonFileName;
    m_eventHandler(compId).setMetadata(metadataJsonFileName);
}

bool Vehicle::sendMessageOnLinkThreadSafe(LinkInterface* link, mavlink_message_t message)
{
    if (!link->isConnected()) {
//        qDebug()<<"sendMessageOnLinkThreadSafe"<<link<<"not connected!";
        return false;
    }

    // Write message into buffer, prepending start sign
    uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
    int len = mavlink_msg_to_send_buffer(buffer, &message);
    link->writeBytesThreadSafe((const char*)buffer, len);

    return true;
}

QString Vehicle::flightMode() const
{
    if (m_standardModes->supported()) {
        return m_standardModes->flightMode(m_custom_mode);
    }
    return m_firmwarePlugin->flightMode(m_base_mode, m_custom_mode);
}

void Vehicle::setArmed(bool armed, bool showError)    {}

bool Vehicle::vtol()  const { return QUAVMAVLink::isVTOL(vehicleType()); }

bool Vehicle::rover() const { return QUAVMAVLink::isRoverBoat(vehicleType());}

void Vehicle::setFlightMode(const QString& flightMode){}

void Vehicle::m_setFlying(bool flying)
{
    if (m_flying != flying) {
        m_flying = flying;
        emit flyingChanged(flying);
    }
}

void Vehicle::m_setLanding(bool landing)
{
    if (armed() && m_landing != landing) {
        m_landing = landing;
        emit landingChanged(landing);
    }
}

void Vehicle::setVtolInFwdFlight(bool vtolInFwdFlight) {}

int Vehicle::m_findMavCommandListEntryIndex(int targetCompId, MAV_CMD command)
{
    for (int i=0; i<m_mavCommandList.count(); i++) {
        const MavCommandListEntry_t& entry = m_mavCommandList[i];
        if (entry.targetCompId == targetCompId && entry.command == command) {return i;}
    }
    return -1;
}

bool Vehicle::m_sendMavCommandShouldRetry(MAV_CMD command)
{
    switch (command) {

        // In general we should not retry any commands. This is for safety reasons. For example you don't want an ARM command
        // to timeout with no response over a noisy link twice and then suddenly have the third try work 6 seconds later. At that
        // point the user could have walked up to the vehicle to see what is going wrong.
        //
        // We do retry commands which are part of the initial vehicle connect sequence. This makes this process work better over noisy
        // links where commands could be lost. Also these commands tend to just be requesting status so if they end up being delayed
        // there are no safety concerns that could occur.
        case MAV_CMD_REQUEST_AUTOPILOT_CAPABILITIES:
        case MAV_CMD_REQUEST_PROTOCOL_VERSION:
        case MAV_CMD_REQUEST_MESSAGE:
        case MAV_CMD_PREFLIGHT_STORAGE:
        case MAV_CMD_RUN_PREARM_CHECKS:
            return true;

        default:
            return false;
    }
}

void Vehicle::m_sendMavCommandWorker(
    bool commandInt, bool showError,
    const MavCmdAckHandlerInfo_t* ackHandlerInfo,
    int targetCompId, MAV_CMD command, MAV_FRAME frame,
    float param1, float param2, float param3, float param4, double param5, double param6, float param7
) {
    SharedLinkInterfacePtr sharedLink = vehicleLinkManager()->primaryLink().lock();
    if (!sharedLink) { return; }

    MavCommandListEntry_t entry;
    entry.useCommandInt  = commandInt;
    entry.targetCompId   = targetCompId;
    entry.command        = command;
    entry.frame          = frame;
    entry.showError      = showError;
    entry.ackHandlerInfo = {};
    if (ackHandlerInfo) {entry.ackHandlerInfo = *ackHandlerInfo;}
    entry.rgParam1        = param1;
    entry.rgParam2        = param2;
    entry.rgParam3        = param3;
    entry.rgParam4        = param4;
    entry.rgParam5        = param5;
    entry.rgParam6        = param6;
    entry.rgParam7        = param7;
    entry.maxTries        = m_sendMavCommandShouldRetry(command) ? m_mavCommandMaxRetryCount : 1;
    entry.ackTimeoutMSecs = sharedLink->linkConfiguration()->isHighLatency() ?
                            m_mavCommandAckTimeoutMSecsHighLatency : m_mavCommandAckTimeoutMSecs;
    entry.elapsedTimer.start();

    m_mavCommandList.append(entry);
    m_sendMavCommandFromList(m_mavCommandList.count()-1);
}

void Vehicle::m_sendMavCommandFromList(int index)
{
    MavCommandListEntry_t commandEntry = m_mavCommandList[index];

    if (commandEntry.tryCount > 1 && !px4Firmware() && commandEntry.command == MAV_CMD_START_RX_PAIR) {
        // The implementation of this command comes from the IO layer and is shared across stacks. So for other firmwares
        // we aren't really sure whether they are correct or not.
        return;
    }

    SharedLinkInterfacePtr sharedLink = vehicleLinkManager()->primaryLink().lock();
    if (!sharedLink) { return; }

    mavlink_message_t msg;

    if (commandEntry.useCommandInt) {
        mavlink_command_int_t cmd;
        memset(&cmd, 0, sizeof(cmd));

        cmd.target_system    = m_id;
        cmd.target_component = commandEntry.targetCompId;
        cmd.command          = commandEntry.command;
        cmd.frame            = commandEntry.frame;
        cmd.param1           = commandEntry.rgParam1;
        cmd.param2           = commandEntry.rgParam2;
        cmd.param3           = commandEntry.rgParam3;
        cmd.param4           = commandEntry.rgParam4;
        cmd.x                = commandEntry.frame == MAV_FRAME_MISSION ? commandEntry.rgParam5 : commandEntry.rgParam5 * 1e7;
        cmd.y                = commandEntry.frame == MAV_FRAME_MISSION ? commandEntry.rgParam6 : commandEntry.rgParam6 * 1e7;
        cmd.z                = commandEntry.rgParam7;

        mavlink_msg_command_int_encode_chan(m_mavlink->getSystemId(), m_mavlink->getComponentId(), sharedLink->mavlinkChannel(), &msg, &cmd);
    } else {
        mavlink_command_long_t cmd;
        memset(&cmd, 0, sizeof(cmd));

        cmd.target_system    = m_id;
        cmd.target_component = commandEntry.targetCompId;
        cmd.command          = commandEntry.command;
        cmd.confirmation     = 0;
        cmd.param1           = commandEntry.rgParam1;
        cmd.param2           = commandEntry.rgParam2;
        cmd.param3           = commandEntry.rgParam3;
        cmd.param4           = commandEntry.rgParam4;
        cmd.param5           = static_cast<float>(commandEntry.rgParam5);
        cmd.param6           = static_cast<float>(commandEntry.rgParam6);
        cmd.param7           = commandEntry.rgParam7;

        mavlink_msg_command_long_encode_chan(m_mavlink->getSystemId(), m_mavlink->getComponentId(), sharedLink->mavlinkChannel(), &msg, &cmd);
    }

    sendMessageOnLinkThreadSafe(sharedLink.get(), msg);
}

void Vehicle::m_handleCommandAck (mavlink_message_t& message)
{
    mavlink_command_ack_t ack;
    mavlink_msg_command_ack_decode(&message, &ack);

    int entryIndex = m_findMavCommandListEntryIndex(message.compid, static_cast<MAV_CMD>(ack.command));
    if (entryIndex != -1) {
        if (ack.result == MAV_RESULT_IN_PROGRESS) {

        } else {
            MavCommandListEntry_t commandEntry = m_mavCommandList.takeAt(entryIndex);

            if (commandEntry.ackHandlerInfo.resultHandler) {
                (*commandEntry.ackHandlerInfo.resultHandler)
                (commandEntry.ackHandlerInfo.resultHandlerData, message.compid, ack, MavCmdResultCommandResultOnly);
            } else {
                if (commandEntry.showError) {
                    switch (ack.result) {
                        case MAV_RESULT_TEMPORARILY_REJECTED: break;
                        case MAV_RESULT_DENIED:               break;
                        case MAV_RESULT_UNSUPPORTED:          break;
                        case MAV_RESULT_FAILED:               break;
                        default: break;
                    }
                }
            }
        }
    } else {

    }
}

void Vehicle::m_waitForMavlinkMessage(
    WaitForMavlinkMessageResultHandler resultHandler, void* resulthandlerData, int messageId, int timeoutMsecs
)
{
    m_waitForMavlinkMessageResultHandler     = resultHandler;
    m_waitForMavlinkMessageResultHandlerData = resulthandlerData;
    m_waitForMavlinkMessageId                = messageId;
}

void Vehicle::m_waitForMavlinkMessageClear(void)
{
    m_waitForMavlinkMessageResultHandler     = nullptr;
    m_waitForMavlinkMessageResultHandlerData = nullptr;
    m_waitForMavlinkMessageId                = 0;
}

void Vehicle::m_waitForMavlinkMessageMessageReceived(const mavlink_message_t& message)
{
    if (m_waitForMavlinkMessageId != 0) {
        WaitForMavlinkMessageResultHandler resultHandler     = m_waitForMavlinkMessageResultHandler;
        void*                              resultHandlerData = m_waitForMavlinkMessageResultHandlerData;
        m_waitForMavlinkMessageClear();
        (*resultHandler)(resultHandlerData, false, message);
    }
}

void Vehicle::requestMessage(
    RequestMessageResultHandler resultHandler, void* resultHandlerData, int compId, int messageId,
    float param1, float param2, float param3, float param4, float param5
)
{
    RequestMessageInfo_t* pInfo = new RequestMessageInfo_t;

    *pInfo                   = {};
    pInfo->vehicle           = this;
    pInfo->msgId             = messageId;
    pInfo->compId            = compId;
    pInfo->resultHandler     = resultHandler;
    pInfo->resultHandlerData = resultHandlerData;

    m_waitForMavlinkMessage(m_requestMessageWaitForMessageResultHandler, pInfo, pInfo->msgId, 1000);

    Vehicle::MavCmdAckHandlerInfo_t handlerInfo = {};
    handlerInfo.resultHandler     = m_requestMessageCmdResultHandler;
    handlerInfo.resultHandlerData = pInfo;

    m_sendMavCommandWorker(
        false,
        false,
        &handlerInfo,
        compId,
        MAV_CMD_REQUEST_MESSAGE,
        MAV_FRAME_GLOBAL,
        messageId,
        param1, param2, param3, param4, param5, 0
    );
}

void Vehicle::m_requestMessageCmdResultHandler (
    void* resultHandlerData, int compId, const mavlink_command_ack_t& ack, MavCmdResultFailureCode_t failureCode
)
{
    RequestMessageInfo_t* pInfo   = static_cast<RequestMessageInfo_t*>(resultHandlerData);
    Vehicle*              vehicle = pInfo->vehicle;

    pInfo->commandAckReceived = true;
    if (ack.result != MAV_RESULT_ACCEPTED) {
        mavlink_message_t                        message;
        RequestMessageResultHandlerFailureCode_t requestMessageFailureCode;

        switch (failureCode) {
            case Vehicle::MavCmdResultCommandResultOnly:
            {
                requestMessageFailureCode = RequestMessageFailureCommandError;
                break;
            }
            case Vehicle::MavCmdResultFailureNoResponseToCommand:
            {
                requestMessageFailureCode = RequestMessageFailureCommandNotAcked;
                break;
            }
            case Vehicle::MavCmdResultFailureDuplicateToCommand:
            {
                requestMessageFailureCode = RequestMessageFailureDuplicateCommand;
                break;
            }
        }

        vehicle->m_waitForMavlinkMessageClear();
        (*pInfo->resultHandler)(pInfo->resultHandlerData, static_cast<MAV_RESULT>(ack.result), requestMessageFailureCode, message);
        return;
    }

    if (pInfo->messageReceived) {
        (*pInfo->resultHandler)(pInfo->resultHandlerData, static_cast<MAV_RESULT>(ack.result), RequestMessageNoFailure, pInfo->message);
        delete pInfo;
    } else {

    }
}

void Vehicle::m_requestMessageWaitForMessageResultHandler (
    void* resultHandlerData, bool noResponsefromVehicle, const mavlink_message_t& message
)
{
    RequestMessageInfo_t* pInfo = static_cast<RequestMessageInfo_t*>(resultHandlerData);
    pInfo->messageReceived = true;
    if (pInfo->commandAckReceived) {
        (*pInfo->resultHandler) (
            pInfo->resultHandlerData, noResponsefromVehicle ? MAV_RESULT_FAILED : MAV_RESULT_ACCEPTED,
            noResponsefromVehicle ? RequestMessageFailureMessageNotReceived : RequestMessageNoFailure, message
        );
    } else {
        // Result handler will be called when we get the Ack
        pInfo->message = message;
    }
}

QString Vehicle::vehicleImageCompass() const
{
    if (m_firmwarePlugin) return m_firmwarePlugin->vehicleImageCompass(this);
    else                  return QString();
}

void Vehicle::setFirmwareVersion(int majorVersion, int minorVersion, int patchVersion, FIRMWARE_VERSION_TYPE versionType)
{
    m_firmwareMajorVersion = majorVersion;
    m_firmwareMinorVersion = minorVersion;
    m_firmwarePatchVersion = patchVersion;
    m_firmwareVersionType  = versionType;
    emit firmwareVersionChanged();
}

void Vehicle::setFirmwareCustomVersion(int majorVersion, int minorVersion, int patchVersion)
{
    m_firmwareCustomMajorVersion = majorVersion;
    m_firmwareCustomMinorVersion = minorVersion;
    m_firmwareCustomPatchVersion = patchVersion;
    emit firmwareCustomVersionChanged();
}



