#pragma once

#include "StateMachine.h"
#include "comm/QUAVMAVLink.h"
#include "Vehicle.h"

class Vehicle;
class InitialConnectStateMachine : public StateMachine
{
    Q_OBJECT

public:
    InitialConnectStateMachine(Vehicle* vehicle);

    // Overrides from StateMachine
    int            stateCount      (void) const final;
    const StateFn* rgStates        (void) const final;
    void           statesCompleted (void) const final;

    void advance() override;

private slots:
    void standardModesRequestCompleted();

private:
    static void m_stateRequestAutopilotVersion      (StateMachine* stateMachine);
    static void m_stateRequestProtocolVersion       (StateMachine* stateMachine);
    static void m_stateRequestStatndardModes        (StateMachine* stateMachine);
    static void m_stateRequestCompInfo              (StateMachine* stateMachine);
    static void m_stateRequestCompInfoComplete      (void* requestAllCompleteFnData);
    static void m_stateRequestParameters            (StateMachine* stateMachine);
    static void m_stateRequestMission               (StateMachine* stateMachine);
    static void m_stateRequestGeoFence              (StateMachine* stateMachine);
    static void m_stateRequestRallyPoints           (StateMachine* stateMachine);
    static void m_stateSignalInitialConnectComplete (StateMachine* stateMachine);

    static void m_autopilotVersionRequestMessageHandler(
        void* resultHandlerData, MAV_RESULT commandResult,
        Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
    );
    static void m_protocolVersionRequestMessageHandler (
        void* resultHandlerData, MAV_RESULT commandResult,
        Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
    );

    Vehicle* m_vehicle;

    static const StateFn m_rgStates[];
    static const int     m_cStates;
};
