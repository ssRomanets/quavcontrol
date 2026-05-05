#include <QSharedPointer>

#include "EventHandler.h"

Q_DECLARE_METATYPE(QSharedPointer<events::parser::ParsedEvent>);

EventHandler::EventHandler(QObject* parent, const QString& profile, handle_event_f handleEventCB,
            send_request_event_message_f sendRequestCB,
            uint8_t ourSystemId, uint8_t ourComponentId, uint8_t systemId, uint8_t componentId)
    : QObject(parent), m_timer(parent),
    m_handleEventCB(handleEventCB),
    m_sendRequestCB(sendRequestCB),
    m_compid(componentId)
{
    qDebug()<<"EventHandler::EventHandler m_pendingEvents.size() 1"<<" "<<m_pendingEvents.size();

    auto error_cb = [componentId, this](int num_events_lost) {
        m_healthAndArmingChecks.reset();
        qWarning() << "Events got lost:" << num_events_lost << "comp_id:" << componentId;
    };

    auto timeout_cb = [this](int timeout_ms) {
        if (timeout_ms < 0) {
            m_timer.stop();
        } else {
            m_timer.setSingleShot(true);
            m_timer.start(timeout_ms);
        }
    };

    m_parser.setProfile(profile.toStdString());

    m_parser.formatters().url = [](const std::string& content, const std::string& link) {
        return "<a href=\""+link+"\">"+content+"</a>"; };

    m_parser.formatters().param = [](const std::string& content) {
        return "<a href=\"param://"+content+"\">"+content+"</a>"; };

    m_parser.formatters().escape = [](const std::string& str) {
        return QString::fromStdString(str).toHtmlEscaped().toStdString(); };

    events::ReceiveProtocol::Callbacks callbacks{error_cb, m_sendRequestCB,
        std::bind(&EventHandler::gotEvent, this, std::placeholders::_1), timeout_cb};
    m_protocol = new events::ReceiveProtocol(callbacks, ourSystemId, ourComponentId, systemId, componentId);

    connect(&m_timer, &QTimer::timeout, this, [this]() { m_protocol->timerEvent(); });

    qRegisterMetaType<QSharedPointer<events::parser::ParsedEvent>>("ParsedEvent");
}

EventHandler::~EventHandler()
{
    delete m_protocol;
}

void EventHandler::gotEvent(const mavlink_event_t& event)
{
    qDebug()<<"void EventHandler::gotEvent(const mavlink_event_t& event)";

    if (!m_parser.hasDefinitions()) {
        if (m_pendingEvents.size() > 50) { // limit size (not expected to happen)
            m_pendingEvents.clear();
        }
        qDebug() << "No metadata, queuing event, ID:" << event.id << "num pending:" << m_pendingEvents.size();
        m_pendingEvents.push_back(event);
        return;
    }

    std::unique_ptr<events::parser::ParsedEvent> parsed_event = m_parser.parse(event);
    if (parsed_event == nullptr) {
        qWarning() << "Got Event w/o known metadata: ID:" << event.id << "comp id:" << m_compid;
        return;
    }

    qDebug() << "Got Event: ID:" << parsed_event->id() << "namespace:" << parsed_event->eventNamespace().c_str() <<
            "name:" << parsed_event->name().c_str() << "msg:" << parsed_event->message().c_str();

    if (m_healthAndArmingChecks.handleEvent(*parsed_event)) {
        m_healthAndArmingChecksValid = true;
        qDebug()<<"emit healthAndArmingChecksUpdated();";
        emit healthAndArmingChecksUpdated();
    }
    m_handleEventCB(std::move(parsed_event));
}

void EventHandler::handleEvents(const mavlink_message_t& message)
{
    qDebug()<<"void EventHandler::handleEvents(const mavlink_message_t& message)";
    m_protocol->processMessage(message);
}

void EventHandler::setMetadata(const QString &metadataJsonFileName)
{
    qDebug()<<"void EventHandler::setMetadata(const QString &metadataJsonFileName)";

    if (m_parser.loadDefinitionsFile(metadataJsonFileName.toStdString())) {
        if (m_parser.hasDefinitions()) {
            // do we have queued events?
            for (const auto& event : m_pendingEvents) {
                gotEvent(event);
            }
            m_pendingEvents.clear();
        }
    } else {
        qWarning() << "Failed to load events JSON metadata file";
    }
}

int EventHandler::getModeGroup(int32_t customMode)
{
    events::parser::Parser::NavigationModeGroups groups = m_parser.navigationModeGroups(m_compid);
    for (auto groupIter : groups.groups) {
        if (groupIter.second.find(customMode) != groupIter.second.end()) {
            return groupIter.first;
        }
    }
    return -1;
}
