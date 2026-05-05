#pragma once

#include "comm/QUAVMAVLink.h"

#include <QString>
#include <QVector>
#include <QTimer>

#include <functional>

#include <libevents/libs/cpp/protocol/receive.h>
#include <libevents/libs/cpp/parse/health_and_arming_checks.h>
#include <libevents/libs/cpp/parse/parser.h>
#include <libevents/libs/cpp/generated/events_generated.h>

class EventHandler : public QObject
{
    Q_OBJECT

public:
    using send_request_event_message_f = std::function<void(const mavlink_request_event_t& msg)>;
    using handle_event_f               = std::function<void(std::unique_ptr<events::parser::ParsedEvent>)>;

    EventHandler(
        QObject* parent, const QString& profile, handle_event_f handleEventCB,
        send_request_event_message_f sendRequestCB, uint8_t ourSystemId, uint8_t ourComponentId,
        uint8_t systemId, uint8_t componentId
    );

    ~EventHandler();

    void handleEvents(const mavlink_message_t& message);

    void setMetadata(const QString& metadataJsonFileName);

    const events::HealthAndArmingChecks::Results& healthAndArmingCheckResults() const { return m_healthAndArmingChecks.results(); }
    bool healthAndArmingCheckResultsValid() const { return m_healthAndArmingChecksValid; }

    int getModeGroup(int32_t customMode);

signals:
    void healthAndArmingChecksUpdated();

private:
    void gotEvent(const mavlink_event_t& event);

    events::ReceiveProtocol* m_protocol{nullptr};
    QTimer m_timer;
    events::parser::Parser m_parser;

    events::HealthAndArmingChecks m_healthAndArmingChecks;
    bool m_healthAndArmingChecksValid {false};
    QVector<mavlink_event_t> m_pendingEvents;
    handle_event_f m_handleEventCB;

    send_request_event_message_f m_sendRequestCB;
    const uint8_t m_compid;
};





