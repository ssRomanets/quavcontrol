#include "MAVLinkProtocol.h"
#include "QUAVToolbox.h"
#include "QUAVApplication.h"
#include "SettingsManager.h"
#include "AppSettings.h"

const char* MAVLinkProtocol::m_tempLogFileTemplate = "FlightDataXXXXXX";
const char* MAVLinkProtocol::m_logFileExtension    = "mavlink";

/**
 * The default constructor will create a new MAVLink object sending heartbeats at
 * the MAVLINK_HEARTBEAT_DEFAULT_RATE to all connected links.
 */
MAVLinkProtocol::MAVLinkProtocol(QUAVApplication* app, QUAVToolbox* toolbox)
               : QUAVTool(app, toolbox)
               , systemId(255)
               , m_current_version(100)
               , m_logSuspendError(false)
               , m_logSuspendReply(false)
               , m_vehicleWasArmed(false)
               , m_tempLogFile(QString("%2.%3").arg(m_tempLogFileTemplate).arg(m_logFileExtension))
               , m_linkMgr(nullptr)
{
    qRegisterMetaType<mavlink_message_t>("mavlink_message_t");

    memset(totalReceiveCounter, 0, sizeof(totalReceiveCounter));
    memset(totalLossCounter   , 0, sizeof(totalLossCounter   ));
    memset(runningLossPercent , 0, sizeof(runningLossPercent ));
    memset(firstMessage       , 0, sizeof(firstMessage       ));

    memset(&m_status          , 0, sizeof(m_status));
    memset(&m_message         , 0, sizeof(m_message       ));
}

MAVLinkProtocol::~MAVLinkProtocol() {}

/** @return System id of this application */
int MAVLinkProtocol::getSystemId() const
{
    return systemId;
}

/** @return Component id of this application */
int MAVLinkProtocol::getComponentId()
{
    return MAV_COMP_ID_MISSIONPLANNER;
}

void MAVLinkProtocol::setVersion(unsigned version)
{
    QList<SharedLinkInterfacePtr> sharedLinks = m_linkMgr->links();

    for (int i = 0; i < sharedLinks.length(); i++) {
        mavlink_status_t* mavlinkStatus = mavlink_get_channel_status(sharedLinks[i].get()->mavlinkChannel());

        // Set flags for version
        if (version < 200) {
            mavlinkStatus->flags |=  MAVLINK_STATUS_FLAG_OUT_MAVLINK1;
        } else {
            mavlinkStatus->flags &= ~MAVLINK_STATUS_FLAG_OUT_MAVLINK1;
        }
    }

    m_current_version = version;
}

void MAVLinkProtocol::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    m_linkMgr = m_toolbox->linkManager();

    connect(this, &MAVLinkProtocol::protocolStatusMessage, m_app, &QUAVApplication::criticalMessageBoxOnMainThread);
    connect(this, &MAVLinkProtocol::saveTelemetryLog,      m_app, &QUAVApplication::saveTelemetryLogOnMainThread);
}

void MAVLinkProtocol::resetMetadataforLink(LinkInterface* link)
{
    int channel = link->mavlinkChannel();
    totalReceiveCounter[channel] = 0;
    totalLossCounter   [channel] = 0;
    runningLossPercent [channel] = 0;
    for (int i = 0; i < 256; i++) { firstMessage[channel][i] = 1; }
    link->setDecodedFirstMavlinkPacket(false);
}

/**
 * This method parses all outcoming bytes and log a MAVLink packet.
 * @param link The interface to read from
 * @see LinkInterface
 **/
void MAVLinkProtocol::logSentBytes(LinkInterface* link, QByteArray b) {

    uint8_t bytes_time[sizeof(quint64)];

    Q_UNUSED(link);
    if (!m_logSuspendError && !m_logSuspendReply && m_tempLogFile.isOpen()) {

        quint64 time = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch()*1000);
        qToBigEndian(time, bytes_time);

        b.insert(0, QByteArray((const char*)bytes_time, sizeof(bytes_time)));

        int len = b.count();
        if (m_tempLogFile.write(b) != len) {
            emit protocolStatusMessage(tr("MAVLink Protocol"), tr("MAVLink Logging failed. Could not write to file %1, logging disabled.").arg(m_tempLogFile.fileName()));
            m_stopLogging();
            m_logSuspendError = true;
        }
    }
}

/**
 * This method parses all incoming bytes and constructs a MAVLink packet.
 * It can handle multiple links in parallel, as each link has it's own buffer/
 * parsing state machine.
 * @param link The interface to read from
 * @see LinkInterface
 **/
void MAVLinkProtocol::receiveBytes(LinkInterface* link, QByteArray b)
{
    // Since receiveBytes signals cross threads we can end up with signals in the queue
    // that come through after the link is disconnected. For these we just drop the data
    // since the link is closed.
    SharedLinkInterfacePtr linkPtr = m_linkMgr->sharedLinkInterfacePointerForLink(link, true);
    if (!linkPtr) {
//        qDebug()<<"receiveBytes: link gone!"<<b.size()<<" bytes arrived too late";
        return;
    }

    uint8_t mavlinkChannel = link->mavlinkChannel();

    for (int position = 0; position < b.size(); position++) {
        if (mavlink_parse_char(mavlinkChannel, static_cast<uint8_t>(b[position]), &m_message, &m_status)) {
            //Got a valid message
            if (!link->decodedFirstMavlinkPacket()) {
                link->setDecodedFirstMavlinkPacket(true);
                mavlink_status_t* mavlinkStatus = mavlink_get_channel_status(mavlinkChannel);
                if (
                    !(mavlinkStatus->flags & MAVLINK_STATUS_FLAG_IN_MAVLINK1) &&
                     (mavlinkStatus->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1)
                ) {
//                    qDebug()<<"Switching outbound to mavlink 2.0 due to incoming mavlink 2.0 packet:"
//                            <<mavlinkStatus<<mavlinkChannel<<mavlinkStatus->flags;
                    mavlinkStatus->flags &= ~MAVLINK_STATUS_FLAG_OUT_MAVLINK1;
                    // Set all links to v2
                    setVersion(200);
                }
            }

            // MAVLink Status
            uint8_t lastSeq     = lastIndex[m_message.sysid][m_message.compid];
            uint8_t expectedSeq = lastSeq + 1;

            // Increase receive counter
            totalReceiveCounter[mavlinkChannel]++;

            // Determine what the next expected sequence number is, accounting for
            // never having seen a message for this system/component pair.
            if (firstMessage[m_message.sysid][m_message.compid]) {
                firstMessage[m_message.sysid][m_message.compid] = 0;
                lastSeq     = m_message.seq;
                expectedSeq = m_message.seq;
            }

            // And if we didn't encounter that sequence number, record the error int foo = 0;
            if (m_message.seq != expectedSeq)
            {
                int lostMessages = 0;

                //-- Account for overflow during packet loss
                if (m_message.seq < expectedSeq) {lostMessages = (m_message.seq + 255) - expectedSeq;}
                else                             {lostMessages =  m_message.seq        - expectedSeq;}

                // Log how many were lost
                totalLossCounter[mavlinkChannel] += static_cast<uint64_t>(lostMessages);
            }

            // And update the last sequence number for this system/component pair
            lastIndex[m_message.sysid][m_message.compid] = m_message.seq;

            //Calculate new loss ratio
            uint64_t totalSent = totalReceiveCounter[mavlinkChannel] + totalLossCounter[mavlinkChannel];
            float receiveLossPercent = static_cast<float>(
                static_cast<double>(totalLossCounter[mavlinkChannel])/static_cast<double>(totalSent)
            );
            receiveLossPercent *= 100.0f;
            receiveLossPercent = (receiveLossPercent * 0.5f) + (runningLossPercent[mavlinkChannel] * 0.5f);
            runningLossPercent[mavlinkChannel] = receiveLossPercent;

            // MAVLink forwarding
            bool forwardingEnabled = m_app->toolbox()->settingsManager()->appSettings()->forwardMavlink()->rawValue().toBool();
            if (forwardingEnabled) {
                SharedLinkInterfacePtr forwardingLink = m_linkMgr->mavlinkForwardingLink();

                if (forwardingLink) {
                    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
                    int len = mavlink_msg_to_send_buffer(buf, &m_message);
//                    qDebug()<<"len"<<" "<<len;
                    forwardingLink->writeBytesThreadSafe((const char*)buf, len);
                }
            }

            // MAVLink forwarding support
            bool forwartingSupportEnabled = m_linkMgr->mavlinkSupportForwardingEnabled();
            if (forwartingSupportEnabled) {
                SharedLinkInterfacePtr forwardingSupportLink = m_linkMgr->mavlinkForwardingSupportLink();
                if (forwartingSupportEnabled) {
                    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
                    int len = mavlink_msg_to_send_buffer(buf, &m_message);
                    forwardingSupportLink->writeBytesThreadSafe((const char*)buf, len);
                }
            }

            if (m_message.msgid == MAVLINK_MSG_ID_HEARTBEAT) {
                m_startLogging();
                mavlink_heartbeat_t heartbeat;
                mavlink_msg_heartbeat_decode(&m_message, &heartbeat);
                emit vehicleHeartbeatInfo(link, m_message.sysid, m_message.compid, heartbeat.autopilot, heartbeat.type);
            }

            // The packet is emitted as a whole, as it is only 255 - 261 bytes short
            // kind of inefficient, but no issue for a groundstation pc.
            // It buys as reentrancy for the whole code over all threads

            emit messageReceived(link, m_message);

            // Anyone handling the message could close the connection, which deletes the link,
            // so we check if it's expired
            if (1 == linkPtr.use_count()) { break;}

            //Reset message parsing
            memset(&m_status, 0, sizeof(m_status));
            memset(&m_message, 0, sizeof(m_message));
        }
    }
}

void MAVLinkProtocol::m_startLogging(void)
{

}

void MAVLinkProtocol::m_stopLogging(void)
{
    if (m_tempLogFile.isOpen()) {
        if (m_closeLogFile()) {
            if ((m_vehicleWasArmed ||
                m_app->toolbox()->settingsManager()->appSettings()->telemetrySaveNotArmed()->rawValue().toBool()) &&
                m_app->toolbox()->settingsManager()->appSettings()->telemetrySave()->rawValue().toBool() &&
                !m_app->toolbox()->settingsManager()->appSettings()->disableAllPersistence()->rawValue().toBool()
            ) {
                emit saveTelemetryLog(m_tempLogFile.fileName());
            } else {
                QFile::remove(m_tempLogFile.fileName());
            }
        }
    }
    m_vehicleWasArmed = false;
}

bool MAVLinkProtocol::m_closeLogFile(void)
{
    if (m_tempLogFile.isOpen()) {
        if (m_tempLogFile.size() == 0) {
            m_tempLogFile.remove();
            return false;
        } else {
            m_tempLogFile.flush();
            m_tempLogFile.close();
            return true;
        }
    }
    return false;
}
