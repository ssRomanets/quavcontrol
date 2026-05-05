#include "InitialConnectStateMachine.h"
#include "Vehicle.h"
#include "QUAVCorePlugin.h"
#include "QUAVOptions.h"
#include "FirmwarePlugin.h"
#include "ComponentInformationManager.h"

const StateMachine::StateFn InitialConnectStateMachine::m_rgStates[] = {
    InitialConnectStateMachine::m_stateRequestAutopilotVersion,
    InitialConnectStateMachine::m_stateRequestProtocolVersion       ,
    InitialConnectStateMachine::m_stateRequestStatndardModes        ,
    InitialConnectStateMachine::m_stateRequestCompInfo              ,
    InitialConnectStateMachine::m_stateRequestParameters            ,
    InitialConnectStateMachine::m_stateRequestMission               ,
    InitialConnectStateMachine::m_stateRequestGeoFence              ,
    InitialConnectStateMachine::m_stateRequestRallyPoints           ,
    InitialConnectStateMachine::m_stateSignalInitialConnectComplete
};

const int InitialConnectStateMachine::m_cStates =
        sizeof(InitialConnectStateMachine::m_rgStates) / sizeof(InitialConnectStateMachine::m_rgStates[0]);

InitialConnectStateMachine::InitialConnectStateMachine(Vehicle* vehicle)
                          : m_vehicle(vehicle)
{
}

int InitialConnectStateMachine::stateCount(void) const
{
    return m_cStates;
}

const InitialConnectStateMachine::StateFn* InitialConnectStateMachine::rgStates(void) const
{
    return &m_rgStates[0];
}

void InitialConnectStateMachine::statesCompleted(void) const
{
}

void InitialConnectStateMachine::advance()
{
    StateMachine::advance();
}

void InitialConnectStateMachine::m_stateRequestAutopilotVersion      (StateMachine* stateMachine)
{
//    qDebug()<<"InitialConnectStateMachine::m_stateRequestAutopilotVersion";
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(stateMachine);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;
    SharedLinkInterfacePtr      sharedLink     = vehicle->vehicleLinkManager()->primaryLink().lock();

    if (!sharedLink) {
//        qDebug()<<"Skipping REQUEST_MESSAGE:AUTOPILOT_VERSION request due to no primary link";
        connectMachine->advance();
    } else {
        if (sharedLink->linkConfiguration()->isHighLatency() || sharedLink->isPX4Flow() || sharedLink->isLogReplay()) {
//            qDebug()<<"Skipping REQUEST_MESSAGE:AUTOPILOT_VERSION request due to link type";
            connectMachine->advance();
        } else {
//            qDebug()<<"Sending REQUEST_MESSAGE:AUTOPILOT_VERSION";
            vehicle->requestMessage(
                m_autopilotVersionRequestMessageHandler, connectMachine,
                MAV_COMP_ID_AUTOPILOT1, MAVLINK_MSG_ID_AUTOPILOT_VERSION
            );
        }
    }
}

void InitialConnectStateMachine::m_autopilotVersionRequestMessageHandler(
    void* resultHandlerData, MAV_RESULT commandResult,
    Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
)
{
//    qDebug()<<"InitialConnectStateMachine::m_autopilotVersionRequestMessageHandler";

    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(resultHandlerData);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;

    switch (failureCode) {
        case Vehicle::RequestMessageNoFailure: {
//            qDebug() << "AUTOPILOT_VERSION received";

            mavlink_autopilot_version_t autopilotVersion;
            mavlink_msg_autopilot_version_decode(&message, &autopilotVersion);

            vehicle->m_uid = (quint64)autopilotVersion.uid;
            vehicle->m_firmwareBoardVendorId = autopilotVersion.vendor_id;
            vehicle->m_firmwareBoardProductId = autopilotVersion.product_id;
            emit vehicle->vehicleUIDChanged();

            if (autopilotVersion.flight_sw_version != 0) {
                int majorVersion, minorVersion, patchVersion;
                FIRMWARE_VERSION_TYPE versionType;

                majorVersion = (autopilotVersion.flight_sw_version >> (8*3)) & 0xFF;
                minorVersion = (autopilotVersion.flight_sw_version >> (8*2)) & 0xFF;
                patchVersion = (autopilotVersion.flight_sw_version >> (8*1)) & 0xFF;
                versionType  = (FIRMWARE_VERSION_TYPE)((autopilotVersion.flight_sw_version >> (8*0)) & 0xFF);
                vehicle->setFirmwareVersion(majorVersion, minorVersion, patchVersion, versionType);
            }

            if (vehicle->px4Firmware()) {
                // Lower 3 bytes is custom version
                int majorVersion, minorVersion, patchVersion;
                majorVersion = autopilotVersion.flight_custom_version[2];
                minorVersion = autopilotVersion.flight_custom_version[1];
                patchVersion = autopilotVersion.flight_custom_version[0];
                vehicle->setFirmwareCustomVersion(majorVersion, minorVersion, patchVersion);

                // PX4 Firmware stores the first 16 characters of the git hash as binary, with the individual bytes in reverse order
                vehicle->m_gitHash = "";
                for (int i=7; i >=0; i--) {
                    vehicle->m_gitHash.append(QString("%1").arg(autopilotVersion.flight_custom_version[i], 2, 16, QChar('0')));
                }
            } else {
                // APM Firmware stores the first 8 characters of the git hash as an ASCII character string
                char nullStr[9];
                strncpy(nullStr, (char*)autopilotVersion.flight_custom_version, 8);
                nullStr[8] = 0;
                vehicle->m_gitHash = nullStr;
            }

            if (vehicle->m_toolbox->corePlugin()->options()->checkFirmwareVersion() && !vehicle->m_checkLatestStableFWDone) {
                vehicle->m_checkLatestStableFWDone = true;
                vehicle->m_firmwarePlugin->checkIfIsLatestStable(vehicle);
            }

            emit vehicle->gitHashChanged(vehicle->m_gitHash);
            vehicle->m_setCapabilities(autopilotVersion.capabilities);
            break;
        }
        case Vehicle::RequestMessageFailureCommandError: {
//            qDebug() << QStringLiteral("REQUEST_MESSAGE:AUTOPILOT_VERSION command error(%1)").arg(commandResult);
            break;
        }
        case Vehicle::RequestMessageFailureCommandNotAcked: {
//            qDebug() << "REQUEST_MESSAGE:AUTOPILOT_VERSION command never acked";
            break;
        }
        case Vehicle::RequestMessageFailureMessageNotReceived: {
//            qDebug() << "REQUEST_MESSAGE:AUTOPILOT_VERSION command acked but message never received";
            break;
        }
        case Vehicle::RequestMessageFailureDuplicateCommand: {
//            qDebug() << "REQUEST_MESSAGE:AUTOPILOT_VERSION Internal Error: Duplicate command";
            break;
        }
    }

    if (failureCode != Vehicle::RequestMessageNoFailure) {
//        qDebug() << "REQUEST_MESSAGE:AUTOPILOT_VERSION failed. Setting no capabilities";
        uint64_t assumedCapabilities = 0;
        if (vehicle->m_mavlinkProtocolRequestMaxProtoVersion >= 200) {
            // Link already running mavlink 2
            assumedCapabilities |= MAV_PROTOCOL_CAPABILITY_MAVLINK2;
        }
        if (vehicle->px4Firmware() || vehicle->apmFirmware()) {
            // We make some assumptions for known firmware
            assumedCapabilities |= MAV_PROTOCOL_CAPABILITY_MISSION_INT | MAV_PROTOCOL_CAPABILITY_COMMAND_INT |
                                   MAV_PROTOCOL_CAPABILITY_MISSION_FENCE | MAV_PROTOCOL_CAPABILITY_MISSION_RALLY;
        }
        vehicle->m_setCapabilities(assumedCapabilities);
    }

    connectMachine->advance();
}

void InitialConnectStateMachine::m_stateRequestProtocolVersion       (StateMachine* stateMachine)
{
//    qDebug()<<"InitialConnectStateMachine::m_stateRequestProtocolVersion";
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(stateMachine);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;
    SharedLinkInterfacePtr      sharedLink     = vehicle->vehicleLinkManager()->primaryLink().lock();

    if (!sharedLink) {
//        qDebug()<<"Skipping REQUEST_MESSAGE:PROTOCOL_VERSION request due to no primary link";
        connectMachine->advance();
    } else if (vehicle->apmFirmware()) {
//        qDebug()<<"Skipping REQUEST_MESSAGE:PROTOCOL_VERSION request due to Ardupilot firmware";
        connectMachine->advance();
    } else {
//        qDebug()<<"Sending REQUEST_MESSAGE:PROTOCOL_VERSION";
        vehicle->requestMessage(
            m_protocolVersionRequestMessageHandler, connectMachine,
            MAV_COMP_ID_AUTOPILOT1, MAVLINK_MSG_ID_PROTOCOL_VERSION
        );
    }
}

void InitialConnectStateMachine::m_protocolVersionRequestMessageHandler (
    void* resultHandlerData, MAV_RESULT commandResult,
    Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
) {
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(resultHandlerData);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;

//    qDebug()<<"InitialConnectStateMachine::m_protocolVersionRequestMessageHandler";

    switch (failureCode) {
        case Vehicle::RequestMessageNoFailure:
        {
            mavlink_protocol_version_t protoVersion;
            mavlink_msg_protocol_version_decode(&message, &protoVersion);

//            qDebug()<<"PROTOCOL_VERSION received mav_version:"<<protoVersion.max_version;
            vehicle->m_mavlinkProtocolRequestMaxProtoVersion = protoVersion.max_version;
            vehicle->m_mavlinkProtocolRequestComplete        = true;
            vehicle->m_setMaxProtoVersionFromBothSources();

            break;
        }
        case Vehicle::RequestMessageFailureCommandError:
        {
//            qDebug()<< QStringLiteral("REQUEST_MESSAGE PROTOCOL_VERSION command error(%1)").arg(commandResult);
            break;
        }
        case Vehicle::RequestMessageFailureCommandNotAcked:
        {
//            qDebug()<<"REQUEST_MESSAGE PROTOCOL_VERSION command never acked";
            break;
        }
        case Vehicle::RequestMessageFailureMessageNotReceived:
        {
//            qDebug()<< "REQUEST_MESSAGE PROTOCOL_VERSION command acked but message never received";
            break;
        }
        case Vehicle::RequestMessageFailureDuplicateCommand:
        {
//            qDebug() << "REQUEST_MESSAGE PROTOCOL_VERSION Internal Error: Duplicate command";
            break;
        }
    }

    if (failureCode != Vehicle::RequestMessageNoFailure) {
//        // Either the PROTOCOL_VERSION message didn't make it through the pipe from Vehicle->QGC because the pipe is mavlink 1.
//        // Or the PROTOCOL_VERSION message was lost on a noisy connection. Either way the best we can do is fall back to mavlink 1.
//        qDebug() << QStringLiteral("Setting _maxProtoVersion to 100 due to timeout on receiving PROTOCOL_VERSION message.");
        vehicle->m_mavlinkProtocolRequestMaxProtoVersion = 100;
        vehicle->m_mavlinkProtocolRequestComplete        = true;
        vehicle->m_setMaxProtoVersionFromBothSources();
    }

    connectMachine->advance();
}

void InitialConnectStateMachine::m_stateRequestStatndardModes        (StateMachine* stateMachine)
{
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(stateMachine);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;

//    qDebug() << "InitialConnectStateMachine::m_stateRequestStatndardModes";
    connect(
        vehicle->m_standardModes, &StandardModes::requestCompleted,
        connectMachine, &InitialConnectStateMachine::standardModesRequestCompleted
    );
    vehicle->m_standardModes->request();
}

void InitialConnectStateMachine::standardModesRequestCompleted()
{
//    qDebug() << "InitialConnectStateMachine::standardModesRequestCompleted";
    disconnect(
        m_vehicle->m_standardModes, &StandardModes::requestCompleted,
        this, &InitialConnectStateMachine::standardModesRequestCompleted
    );
    advance();
}

void InitialConnectStateMachine::m_stateRequestCompInfo              (StateMachine* stateMachine)
{
//    qDebug() << "InitialConnectStateMachine::m_stateRequestCompInfo";
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(stateMachine);
    Vehicle*                    vehicle        = connectMachine->m_vehicle;

    vehicle->m_componentInformationManager->requestAllComponentInformation(m_stateRequestCompInfoComplete, connectMachine);
}

void InitialConnectStateMachine::m_stateRequestCompInfoComplete      (void* requestAllCompleteFnData)
{
//    qDebug() << "InitialConnectStateMachine::m_stateRequestCompInfoComplete";
    InitialConnectStateMachine* connectMachine = static_cast<InitialConnectStateMachine*>(requestAllCompleteFnData);
    connectMachine->advance();
}

void InitialConnectStateMachine::m_stateRequestParameters            (StateMachine* stateMachine)
{
//    qDebug() << "InitialConnectStateMachine::m_stateRequestParameters";
}

void InitialConnectStateMachine::m_stateRequestMission               (StateMachine* stateMachine)
{

}

void InitialConnectStateMachine::m_stateRequestGeoFence              (StateMachine* stateMachine)
{

}

void InitialConnectStateMachine::m_stateRequestRallyPoints           (StateMachine* stateMachine)
{

}

void InitialConnectStateMachine::m_stateSignalInitialConnectComplete (StateMachine* stateMachine)
{

}
