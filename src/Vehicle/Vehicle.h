#pragma once

#include "FactSystem/FactGroup.h"
#include "comm/QUAVMAVLink.h"
#include "comm/MAVLinkProtocol.h"
#include "FirmwarePlugin/FirmwarePluginManager.h"
#include "FirmwarePlugin/FirmwarePlugin.h"
#include "Joystick/JoystickManager.h"
#include "comm/LinkInterface.h"
#include "QUAVToolbox.h"
#include "StandardModes.h"
#include "SysStatusSensorInfo.h"
#include "EventHandler.h"
#include "VehicleDistanceSensorFactGroup.h"
#include "HealthAndArmingCheckReport.h"
#include "VehicleLinkManager.h"
#include "FTPManager.h"

#include <QElapsedTimer>
#include <QGeoCoordinate>
#include <QObject>
#include <QSharedPointer>
#include <QTimer>

class ParameterManager;
class ComponentInformationManager;
class InitialConnectStateMachine;

class Vehicle : public FactGroup
{
    Q_OBJECT

    friend class InitialConnectStateMachine;
    friend class VehicleLinkManager;

public:
    Vehicle(
        LinkInterface*         link,
        int                    vehicleId,
        int                    defaultComponentId,
        MAV_AUTOPILOT          firmwareType,
        MAV_TYPE               vehicleType,
        FirmwarePluginManager* firmwarePluginManager,
        JoystickManager*       joystickManager
    );

    ~Vehicle();

    /// Sensor bits from sensors*Bits properties
    enum MavlinkSysStatus {
        SysStatusSensorGPS = MAV_SYS_STATUS_SENSOR_GPS
    };

    Q_PROPERTY(int     id                   READ id                                     CONSTANT)
    Q_PROPERTY(bool    armed                READ armed                   WRITE setArmedShowError  NOTIFY armedChanged  )
    Q_PROPERTY(QString flightMode           READ flightMode              WRITE setFlightMode      NOTIFY flightModeChanged  )

    Q_PROPERTY(bool    apmFirmware          READ apmFirmware                                      NOTIFY firmwareTypeChanged)

    Q_PROPERTY(bool    rover                READ rover                                            NOTIFY vehicleTypeChanged)

    Q_PROPERTY(int     sensorsPresentBits   READ sensorsPresentBits                               NOTIFY sensorsPresentBitsChanged)
    Q_PROPERTY(int     sensorsEnabledBits   READ sensorsEnabledBits                               NOTIFY sensorsEnabledBitsChanged)
    Q_PROPERTY(int     sensorsHealthBits    READ sensorsHealthBits                                NOTIFY sensorsHealthBitsChanged)
    Q_PROPERTY(int     sensorsUnhealthyBits READ sensorsUnhealthyBits                             NOTIFY sensorsUnhealthyBitsChanged)

    Q_PROPERTY(bool    vtolInFwdFlight      READ vtolInFwdFlight   WRITE setVtolInFwdFlight       NOTIFY vtolInFwdFlightChanged )

    Q_PROPERTY(QString vehicleImageCompass  READ vehicleImageCompass CONSTANT)

    Q_PROPERTY(bool    readyToFlyAvailable  READ readyToFlyAvailable                              NOTIFY readyToFlyAvailableChanged)
    Q_PROPERTY(bool    readyToFly           READ readyToFly                                       NOTIFY readyToFlyChanged)
    Q_PROPERTY(bool    allSensorsHealthy    READ allSensorsHealthy                                NOTIFY allSensorsHealthyChanged)
    Q_PROPERTY(bool    requiresGpsFix       READ requiresGpsFix                                   NOTIFY requiresGpsFixChanged)

    Q_PROPERTY(bool              flying     READ flying                                           NOTIFY flyingChanged)
    Q_PROPERTY(bool              landing    READ landing                                          NOTIFY landingChanged)

    Q_PROPERTY(ParameterManager*   parameterManager   READ parameterManager CONSTANT)
    Q_PROPERTY(VehicleLinkManager* vehicleLinkManager READ vehicleLinkManager CONSTANT)

    Q_PROPERTY(Fact* z               READ z              CONSTANT)
    Q_PROPERTY(Fact* vz              READ vz            CONSTANT)
    Q_PROPERTY(Fact* roll            READ roll           CONSTANT)
    Q_PROPERTY(Fact* pitch           READ pitch          CONSTANT)
    Q_PROPERTY(Fact* heading         READ heading        CONSTANT)
    Q_PROPERTY(Fact* rollRate        READ rollRate       CONSTANT)
    Q_PROPERTY(Fact* pitchRate       READ pitchRate      CONSTANT)
    Q_PROPERTY(Fact* yawRate         READ yawRate        CONSTANT)
    Q_PROPERTY(Fact* groundSpeed     READ groundSpeed    CONSTANT)
    Q_PROPERTY(Fact* airSpeed        READ airSpeed       CONSTANT)
    Q_PROPERTY(Fact* climbRate       READ climbRate      CONSTANT)
    Q_PROPERTY(Fact* altitudeTuning  READ altitudeTuning CONSTANT)
    Q_PROPERTY(Fact* distanceToHome  READ distanceToHome CONSTANT)
    Q_PROPERTY(Fact* timeToHome      READ timeToHome     CONSTANT)
    Q_PROPERTY(Fact* throttlePct     READ throttlePct    CONSTANT)

    Q_PROPERTY(FactGroup*     distanceSensors READ distanceSensorFactGroup CONSTANT)

    Q_PROPERTY(int firmwareMajorVersion READ firmwareMajorVersion NOTIFY firmwareVersionChanged)
    Q_PROPERTY(int firmwareMinorVersion READ firmwareMinorVersion NOTIFY firmwareVersionChanged)
    Q_PROPERTY(int firmwarePatchVersion READ firmwarePatchVersion NOTIFY firmwareVersionChanged)
    Q_PROPERTY(int firmwareVersionType  READ firmwareVersionType  NOTIFY firmwareVersionChanged)

    Q_PROPERTY(int     firmwareCustomMajorVersion READ firmwareCustomMajorVersion NOTIFY firmwareCustomVersionChanged)
    Q_PROPERTY(int     firmwareCustomMinorVersion READ firmwareCustomMinorVersion NOTIFY firmwareCustomVersionChanged)
    Q_PROPERTY(int     firmwareCustomPatchVersion READ firmwareCustomPatchVersion NOTIFY firmwareCustomVersionChanged)
    Q_PROPERTY(QString gitHash                    READ gitHash                    NOTIFY gitHashChanged)
    Q_PROPERTY(quint64 vehicleUID                 READ vehicleUID                 NOTIFY vehicleUIDChanged)

    QMap<uint8_t, QSharedPointer<EventHandler>> m_events;
    Q_PROPERTY(HealthAndArmingCheckReport* healthAndArmingCheckReport READ healthAndArmingCheckReport CONSTANT)

    // Property accesors
    int id() const { return m_id; }
    MAV_TYPE vehicleType() const { return m_vehicleType; }

    /// Sends a message to the specified link
    /// @return true: message sent, false: Link no longer connected
    bool sendMessageOnLinkThreadSafe(LinkInterface* link, mavlink_message_t message);

    /// Provides access to the Firmware Plugin for this Vehicle
    FirmwarePlugin* firmwarePlugin() {return m_firmwarePlugin;}

    bool armed             () const { return m_armed;}
    void setArmed          (bool armed, bool showError);
    void setArmedShowError (bool armed) { setArmed(armed, true);}

    QString flightMode () const;
    void setFlightMode (const QString& flightMode);

    bool vtol() const;
    bool rover() const;

    bool px4Firmware         () const { return m_firmwareType == MAV_AUTOPILOT_PX4;}
    bool apmFirmware         () const { return m_firmwareType == MAV_AUTOPILOT_ARDUPILOTMEGA;}
    bool flying              () const { return m_flying;}
    bool landing             () const { return m_landing;}
    bool vtolInFwdFlight     () const { return m_vtolInFwdFlight;}

    int sensorsPresentBits   () const { return static_cast<int>(m_onboardControlSensorsPresent);}
    int sensorsEnabledBits   () const { return static_cast<int>(m_onboardControlSensorsEnabled);}
    int sensorsHealthBits    () const { return static_cast<int>(m_onboardControlSensorsHealth);}
    int sensorsUnhealthyBits () const { return static_cast<int>(m_onboardControlSensorsUnhealthy);}

    bool readyToFlyAvailable () const { return m_readyToFlyAvailable; }
    bool readyToFly          () const { return m_readyToFly; }
    bool allSensorsHealthy   () const { return m_allSensorsHealthy; }
    bool requiresGpsFix      () const { return static_cast<bool>(m_onboardControlSensorsEnabled & SysStatusSensorGPS);}

    /// Get the maximum MAVLink protocol version supported
    /// @return the maximum version
    unsigned maxProtoVersion () const {return m_maxProtoVersion; }

    Fact* z                 () {return &m_zFact;}
    Fact* vz                () {return &m_vzFact;}

    Fact* roll              () {return &m_rollFact;}
    Fact* pitch             () {return &m_pitchFact;}
    Fact* heading           () {return &m_headingFact;}

    Fact* rollRate          () {return &m_rollRateFact;}
    Fact* pitchRate         () {return &m_pitchRateFact;}
    Fact* yawRate           () {return &m_yawRateFact;}

    Fact* groundSpeed       () {return &m_groundSpeedFact;}
    Fact* airSpeed          () {return &m_airSpeedFact;}
    Fact* climbRate         () {return &m_climbRateFact;}
    Fact* altitudeTuning    () {return &m_altitudeTuningFact;}
    Fact* distanceToHome    () {return &m_distanceToHomeFact;}
    Fact* timeToHome        () {return &m_timeToHomeFact;}
    Fact* throttlePct       () {return &m_throttlePctFact;}

    FactGroup* distanceSensorFactGroup () { return &m_distanceSensorFactGroup; }

    ParameterManager*            parameterManager   ()       { return m_parameterManager; }
    ParameterManager*            parameterManager   () const { return m_parameterManager; }
    VehicleLinkManager*          vehicleLinkManager () const { return m_vehicleLinkManager; }
    FTPManager*                 ftpManager          () const { return m_ftpManager; }
    ComponentInformationManager* compInfoManager    ()       { return m_componentInformationManager;}

    typedef enum {
        MavCmdResultCommandResultOnly,
        MavCmdResultFailureNoResponseToCommand,
        MavCmdResultFailureDuplicateToCommand
    } MavCmdResultFailureCode_t;

    /// Callback for sendMavCommandWithHandler which handles all acks which are not MAV_RESULT_IN_PROGRESS
    ///     @param resultHandlerData    Opaque data passed in to sendMavCommand call
    ///     @param ack                  Received COMMAND_ACK
    ///     @param failureCode          Failure reason. If not MavCmdResultCommandResultOnly only ack.result == MAV_RESULT_FAILED is valid.
    typedef void (*MavCmdResultHandler) (
        void* resultHandlerData, int compId, const mavlink_command_ack_t& ack, MavCmdResultFailureCode_t failureCode
    );

    // Callback info for sendMavCommandWithHandler
    typedef struct MavCmdAckHandlerInfo_s {
        MavCmdResultHandler resultHandler;
        void*               resultHandlerData;
    } MavCmdAckHandlerInfo_t;

    typedef enum {
        RequestMessageNoFailure,
        RequestMessageFailureCommandError,
        RequestMessageFailureCommandNotAcked,
        RequestMessageFailureMessageNotReceived,
        RequestMessageFailureDuplicateCommand
    } RequestMessageResultHandlerFailureCode_t;

    /// Callback for requestMessage
    ///     @param resultHandlerData    Opaque data which was passed in to requestMessage call
    ///     @param commandResult        Result from ack to REQUEST_MESSAGE command
    ///     @param failureCode          Failure code
    ///     @param message              Received message which was requested
    typedef void (*RequestMessageResultHandler) (
        void* resultHandlerData, MAV_RESULT commandResult, RequestMessageResultHandlerFailureCode_t failureCode,
        const mavlink_message_t& message
    );

    /// Requests the vehicle to send the specified message. Will retry a number of times.
    ///     @param resultHandler Callback for result
    ///     @param resultHandlerData Opaque data passed back to resultHandler
    void requestMessage(
        RequestMessageResultHandler resultHandler, void* resultHandlerData, int compId, int messageId,
        float param1 = 0.0f, float param2 = 0.0f, float param3 = 0.0f, float param4 = 0.0f, float param5 = 0.0f
    );

    int firmwareMajorVersion() const {return m_firmwareMajorVersion;}
    int firmwareMinorVersion() const {return m_firmwareMinorVersion;}
    int firmwarePatchVersion() const {return m_firmwarePatchVersion;}
    int firmwareVersionType()  const {return m_firmwareVersionType;}

    int firmwareCustomMajorVersion() const {return m_firmwareCustomMajorVersion;}
    int firmwareCustomMinorVersion() const {return m_firmwareCustomMinorVersion;}
    int firmwareCustomPatchVersion() const {return m_firmwareCustomPatchVersion;}
    int firmwareBoardVendorId()  const { return m_firmwareBoardVendorId; }
    int firmwareBoardProductId() const { return m_firmwareBoardProductId; }
    void setFirmwareVersion(
        int majorVersion, int minorVersion, int patchVersion,
        FIRMWARE_VERSION_TYPE versionType = FIRMWARE_VERSION_TYPE_OFFICIAL
    );
    void setFirmwareCustomVersion(int majorVersion, int minorVersion, int patchVersion);
    static const int versionNotSetValue = -1;

    QString gitHash()    const { return m_gitHash;}
    quint64 vehicleUID() const { return m_uid; }

    int defaultComponentId() const {return m_defaultComponentId;}

    QString vehicleImageCompass () const;

    bool capabilitiesKnown  () const { return m_capabilityBitsKnown;}
    uint64_t capabilityBits () const { return m_capabilityBits;}

    void m_setFlying(bool flying);
    void m_setLanding(bool landing);    
    void m_setMaxProtoVersion(unsigned version);
    void m_setMaxProtoVersionFromBothSources();

    void setEventsMetadata(uint8_t compId, const QString& metadataJsonFileName);

    HealthAndArmingCheckReport* healthAndArmingCheckReport() { return &m_healthAndArmingCheckReport;}

private:
    void m_handleEvent(uint8_t comp_id, std::unique_ptr<events::parser::ParsedEvent> event);

public slots:
    void setVtolInFwdFlight (bool vtolInFwdFlight);

signals:
    void armedChanged               (bool armed);
    void flightModeChanged          (const QString& flightMode);
    void flyingChanged              (bool flying);
    void landingChanged             (bool landing);
    void vtolInFwdFlightChanged     (bool vtolInFwdFlight);
    void firmwareTypeChanged        ();
    void vehicleTypeChanged         ();

    void capabilitiesKnownChanged   (bool capabilitiesKnown);
    void capabilityBitsChanged      (uint64_t capabilityBits);

    void sensorsPresentBitsChanged   (int sensorsPresentBits);
    void sensorsEnabledBitsChanged   (int sensorsEnabledBits);
    void sensorsHealthBitsChanged    (int sensorsHealthBits);
    void sensorsUnhealthyBitsChanged (int sensorsUnhealthyBits);

    void readyToFlyAvailableChanged (bool readyToFlyAvailable);
    void readyToFlyChanged          (bool readyToFly);
    void allSensorsHealthyChanged   (bool allSensorsHealthy);
    void requiresGpsFixChanged      ();

    void firmwareVersionChanged       ();
    void firmwareCustomVersionChanged ();
    void gitHashChanged               (QString hash);
    void vehicleUIDChanged            ();

    // MAVLink protocol version
    void requestProtocolVersion (unsigned version);

private slots:
    void m_mavlinkMessageReceived (LinkInterface* link, mavlink_message_t message);

private:
    void m_handleHeartbeat          (mavlink_message_t& message);
    void m_handleSysStatus          (mavlink_message_t& message);
    void m_handleExtendedSysState   (mavlink_message_t& message);
    void m_handleCommandAck         (mavlink_message_t& message);
    void m_handleVfrHud             (mavlink_message_t& message);
    void m_handleAttitudeWorker     (double rollRadians, double pitchRadians, double yawRadians);
    void m_handleAttitude           (mavlink_message_t& message);
    void m_handleAttitudeQuaternion (mavlink_message_t& message);
    void m_handleLocalPositionNed   (mavlink_message_t& message);

    void m_commonInit               ();
    void m_setCapabilities          (uint64_t capabilityBits);
    void m_updateArmed              (bool armed);
    bool m_apmArmingNotRequired     ();
    EventHandler& m_eventHandler    (uint8_t compid);

    int m_id;
    int m_defaultComponentId;

    MAV_AUTOPILOT    m_firmwareType;
    MAV_TYPE         m_vehicleType;
    FirmwarePlugin*  m_firmwarePlugin = nullptr;
    MAVLinkProtocol* m_mavlink = nullptr;
    QUAVToolbox*     m_toolbox = nullptr;

    bool             m_flying = false;
    bool             m_landing = false;
    bool             m_vtolInFwdFlight = false;
    uint32_t         m_onboardControlSensorsPresent   = 0;
    uint32_t         m_onboardControlSensorsEnabled   = 0;
    uint32_t         m_onboardControlSensorsHealth    = 0;
    uint32_t         m_onboardControlSensorsUnhealthy = 0;

    bool     m_mavlinkProtocolRequestComplete         = false;
    unsigned m_mavlinkProtocolRequestMaxProtoVersion  = 0;
    unsigned m_maxProtoVersion                        = 0;
    bool     m_capabilityBitsKnown                    = false;
    uint64_t m_capabilityBits                         = 0;
    bool     m_receivingAttitudeQuaternion            = false;
    bool     m_readyToFlyAvailable                    = false;
    bool     m_readyToFly                             = false;
    bool     m_allSensorsHealthy                      = false;

    SysStatusSensorInfo m_sysStatussensorInfo;

    ParameterManager*            m_parameterManager            = nullptr;
    FirmwarePluginManager*       m_firmwarePluginManager       = nullptr;
    JoystickManager*             m_joystickManager             = nullptr;
    ComponentInformationManager* m_componentInformationManager =  nullptr;

    bool     m_armed                          = false;
    uint8_t  m_base_mode                      = 0;
    uint32_t m_custom_mode                    = 0;
    uint32_t m_custom_mode_user_intention     = 0;
    bool     m_has_custom_mode_user_intention = false;

    uint8_t m_compID                               = 0;
    bool    m_heardFrom                            = false;

    bool m_checkLatestStableFWDone = false;
    int  m_firmwareMajorVersion = versionNotSetValue;
    int  m_firmwareMinorVersion = versionNotSetValue;
    int  m_firmwarePatchVersion = versionNotSetValue;
    int  m_firmwareCustomMajorVersion = versionNotSetValue;
    int  m_firmwareCustomMinorVersion = versionNotSetValue;
    int  m_firmwareCustomPatchVersion = versionNotSetValue;
    FIRMWARE_VERSION_TYPE m_firmwareVersionType = FIRMWARE_VERSION_TYPE_OFFICIAL;

    // Vendor and Product as reported from the first autopilot version message
    // during the initial connect. They may be zero eg ArduPilot SITL reports 0
    // by default.
    uint16_t m_firmwareBoardVendorId = 0;
    uint16_t m_firmwareBoardProductId = 0;

    QString m_gitHash;
    quint64 m_uid = 0;

    HealthAndArmingCheckReport m_healthAndArmingCheckReport;

    /// Callback for waitForMavlinkMessage
    ///     @param resultHandleData     Opaque data passed in to waitForMavlinkMessage call
    ///     @param commandResult        Ack result for command send
    ///     @param noReponseFromVehicle true: The vehicle did not responsed to the COMMAND_LONG message
    typedef void (*WaitForMavlinkMessageResultHandler) (void* resultHandlerData, bool noResponsefromVehicle, const mavlink_message_t& message);

    /// Waits for the specified msecs for the message to be received. Calls timeoutHandler if not received.
    void m_waitForMavlinkMessage(
        WaitForMavlinkMessageResultHandler resultHandler, void* resulthandlerData, int messageId, int timeoutMsecs
    );
    void m_waitForMavlinkMessageClear(void);

    int                                m_waitForMavlinkMessageId                = 0;

    WaitForMavlinkMessageResultHandler m_waitForMavlinkMessageResultHandler     = nullptr;
    void*                              m_waitForMavlinkMessageResultHandlerData = nullptr;

    void m_waitForMavlinkMessageMessageReceived(const mavlink_message_t& message);

    // requestMessage handling
    typedef struct RequestMessageInfo {
        Vehicle* vehicle                           = nullptr;
        int      msgId;
        int      compId;
        RequestMessageResultHandler resultHandler;
        void* resultHandlerData;
        bool commandAckReceived                    = false;
        bool messageReceived                       = false;
        mavlink_message_t message;

    } RequestMessageInfo_t;

    static void m_requestMessageCmdResultHandler (
        void* resultHandlerData, int compId, const mavlink_command_ack_t& ack, MavCmdResultFailureCode_t failureCode
    );
    static void m_requestMessageWaitForMessageResultHandler (
        void* resultHandlerData, bool noResponsefromVehicle, const mavlink_message_t& message
    );

    typedef struct MavCommandListEntry {
        int                    targetCompId    = MAV_COMP_ID_AUTOPILOT1;
        bool                   useCommandInt   = false;
        MAV_CMD                command;
        MAV_FRAME              frame;
        float                  rgParam1        = 0;
        float                  rgParam2        = 0;
        float                  rgParam3        = 0;
        float                  rgParam4        = 0;
        float                  rgParam5        = 0;
        float                  rgParam6        = 0;
        float                  rgParam7        = 0;
        bool                   showError       = true;
        MavCmdAckHandlerInfo_t ackHandlerInfo;
        int                    maxTries = m_mavCommandMaxRetryCount;
        int                    tryCount = 0;
        QElapsedTimer          elapsedTimer;
        int                    ackTimeoutMSecs = m_mavCommandAckTimeoutMSecs;
    } MavCommandListEntry_t;

    QList<MavCommandListEntry_t> m_mavCommandList;
    QTimer                       m_mavCommandResponseCheckTimer;
    static const int             m_mavCommandMaxRetryCount              = 3;
    static const int             m_mavCommandResponseCheckTimeoutMSecs  = 500;
    static const int             m_mavCommandAckTimeoutMSecs            = 3000;
    static const int             m_mavCommandAckTimeoutMSecsHighLatency = 120000;

    void m_sendMavCommandWorker(
        bool commandInt, bool showError,
        const MavCmdAckHandlerInfo_t* ackHandlerInfo,
        int compid, MAV_CMD command, MAV_FRAME frame,
        float param1, float param2, float param3, float param4, double param5, double param6, float param7
    );
    void m_sendMavCommandFromList(int index);

    int  m_findMavCommandListEntryIndex(int targetCompId, MAV_CMD command);
    bool m_sendMavCommandShouldRetry(MAV_CMD command);

    float m_altitudeTuningOffset = qQNaN();

    // FactGroup facts
    Fact m_zFact;
    Fact m_vzFact;

    Fact m_rollFact;
    Fact m_pitchFact;
    Fact m_headingFact;

    Fact m_rollRateFact;
    Fact m_pitchRateFact;
    Fact m_yawRateFact;

    Fact m_groundSpeedFact;
    Fact m_airSpeedFact;
    Fact m_climbRateFact;
    Fact m_altitudeTuningFact;
    Fact m_distanceToHomeFact;
    Fact m_timeToHomeFact;
    Fact m_throttlePctFact;

    VehicleDistanceSensorFactGroup m_distanceSensorFactGroup;

    VehicleLinkManager*         m_vehicleLinkManager         = nullptr;
    FTPManager*                 m_ftpManager         = nullptr;
    InitialConnectStateMachine* m_initialConnectStateMachine = nullptr;
    StandardModes*              m_standardModes              = nullptr;

    static const char* m_zFactName;
    static const char* m_vzFactName;
    static const char* m_rollFactName;
    static const char* m_pitchFactName;
    static const char* m_headingFactName;
    static const char* m_rollRateFactName;
    static const char* m_pitchRateFactName;
    static const char* m_yawRateFactName;
    static const char* m_groundSpeedFactName;
    static const char* m_airSpeedFactName;
    static const char* m_climbRateFactName;
    static const char* m_altitudeTuningFactName;
    static const char* m_distanceToHomeFactName;
    static const char* m_timeToHomeFactName;
    static const char* m_throttlePctFactName;

    static const char* m_distanceSensorFactGroupName;

    static const int   m_vehicleUIUpdateRateMSecs = 100;
};
