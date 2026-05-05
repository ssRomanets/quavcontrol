#include "LinkManager.h"
#include "SettingsManager.h"
#include "SerialLink.h"
#include "QUAVApplication.h"
#include "comm/QUAVSerialPortInfo.h"

#include <iostream>

const char* LinkManager::m_mavlinkForwardingLinkName = "MAVLink Forwarding Link";
const char* LinkManager::m_mavlinkForwardingSupportLinkName = "MAVLink Support Forwarding Link";

const int LinkManager::m_autoconnectUpdateTimerMSecs  = 1000;
const int LinkManager::m_autoconnectConnectDelayMSecs = 6000;

LinkManager::LinkManager(QUAVApplication* app, QUAVToolbox* toolbox)
           : QUAVTool(app, toolbox)
           , m_connectionsSuspended(false)
           , m_autoConnectSettings(nullptr)
           , m_mavlinkProtocol(nullptr)
{
}

LinkManager::~LinkManager() {}

void LinkManager::disconnectAll(void)
{
    QList<SharedLinkInterfacePtr> links = m_rgLinks;
    for (const SharedLinkInterfacePtr& sharedLink: links) { sharedLink->disconnect();}
}

void LinkManager::m_linkDisconnected(void)
{
    LinkInterface* link = qobject_cast<LinkInterface*>(sender());

    if (!link || !containsLink(link)) {return;}

    disconnect(link, &LinkInterface::communicationError, m_app,             &QUAVApplication::criticalMessageBoxOnMainThread);
    disconnect(link, &LinkInterface::bytesReceived,      m_mavlinkProtocol, &MAVLinkProtocol::receiveBytes);
    disconnect(link, &LinkInterface::bytesSent,          m_mavlinkProtocol, &MAVLinkProtocol::logSentBytes);
    disconnect(link, &LinkInterface::disconnected,       this,              &LinkManager::m_linkDisconnected);

    link->m_freeMavlinkChannel();
}

SharedLinkInterfacePtr LinkManager::sharedLinkInterfacePointerForLink(LinkInterface* link, bool ignoreNull)
{
    for (int i=0; i<m_rgLinks.count(); i++)
    {
         if (m_rgLinks[i].get() == link) {
             return m_rgLinks[i];
         }
    }

    if (!ignoreNull) qWarning()<<"LinkManager::sharedLinkInterfaceForLink returning nullptr";
    return SharedLinkInterfacePtr(nullptr);
}

void LinkManager::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    m_autoConnectSettings = toolbox->settingsManager()->autoConnectSettings();
    m_mavlinkProtocol     = toolbox->mavlinkProtocol();

    connect(&m_portListTimer, &QTimer::timeout, this, &LinkManager::m_updateAutoConnectLinks);
    m_portListTimer.start(m_autoconnectUpdateTimerMSecs);
}

uint8_t LinkManager::allocateMavlinkChannel(void)
{
    // Find a mavlink channel to use for this link
    for (uint8_t mavlinkChannel = 0; mavlinkChannel < MAVLINK_COMM_NUM_BUFFERS; mavlinkChannel++)
    {
        if (!(m_mavlinkChannelUsedBitMask & 1 << mavlinkChannel)) {
            mavlink_reset_channel_status(mavlinkChannel);

            //Start the channel on Mav 1 protocol
            mavlink_status_t* mavlinkStatus = mavlink_get_channel_status(mavlinkChannel);
            mavlinkStatus->flags |= MAVLINK_STATUS_FLAG_IN_MAVLINK1;
            m_mavlinkChannelUsedBitMask |= 1 << mavlinkChannel;

//            qDebug() << "allocateMavlinkChannel" << mavlinkChannel;
            return mavlinkChannel;
        }
    }
    qWarning()<<"allocateMavlinkChannel: all channels reserved!";
    return invalidMavlinkChannel();
}

bool LinkManager::containsLink(LinkInterface* link)
{
    for (int i = 0; i < m_rgLinks.count(); i++) {
        if (m_rgLinks[i].get() == link) {
            return true;
        }
    }
    return false;
}

void LinkManager::freeMavlinkChannel(uint8_t channel)
{
//    qDebug()<<"freeMavlinkChannel"<<channel;
    if (invalidMavlinkChannel() == channel) { return; }
    m_mavlinkChannelUsedBitMask &= ~(1 << channel);
}

bool LinkManager::createConnectedLink(SharedLinkConfigurationPtr& config, bool isPX4Flow)
{
    SharedLinkInterfacePtr link = nullptr;

    switch (config->type())
    {
        case LinkConfiguration::TypeSerial:
        {
            link = std::make_shared<SerialLink>(config, isPX4Flow);
            break;
        }

        default: break;
    }

    if (link) {
        if (false == link->m_allocateMavlinkChannel()) {
            qWarning() << "Link failed to setup mavlink channels";
            return false;
        }

        m_rgLinks.append(link);

        connect(link.get(), &LinkInterface::communicationError, m_app,             &QUAVApplication::criticalMessageBoxOnMainThread);
        connect(link.get(), &LinkInterface::bytesReceived,      m_mavlinkProtocol, &MAVLinkProtocol::receiveBytes);
        connect(link.get(), &LinkInterface::bytesSent,          m_mavlinkProtocol, &MAVLinkProtocol::logSentBytes);
        connect(link.get(), &LinkInterface::disconnected,       this,              &LinkManager::m_linkDisconnected);

        m_mavlinkProtocol->resetMetadataforLink(link.get());
        m_mavlinkProtocol->setVersion(m_mavlinkProtocol->getCurrentVersion());

//        qDebug()<<"bool LinkManager::createConnectedLink !link->m_connect()";

        if (!link->m_connect()) {
//            link->m_freeMavlinkChannel();
//            m_rgLinks.removeAt(m_rgLinks.indexOf(link));
            return false;
        }
    }

    return false;
}

SharedLinkInterfacePtr LinkManager::mavlinkForwardingLink()
{
    for (auto& link : m_rgLinks) {
        SharedLinkConfigurationPtr linkConfig = link->linkConfiguration();
        if (linkConfig->type() == LinkConfiguration::TypeUdp && linkConfig->name() == m_mavlinkForwardingLinkName) {
            return link;
        }
    }
    return nullptr;
}

SharedLinkInterfacePtr LinkManager::mavlinkForwardingSupportLink()
{
    for (auto& link : m_rgLinks) {
        SharedLinkConfigurationPtr linkConfig = link->linkConfiguration();
        if (linkConfig->type() == LinkConfiguration::TypeUdp && linkConfig->name() == m_mavlinkForwardingSupportLinkName) {
            return link;
        }
    }
    return nullptr;
}

void LinkManager::setConnectionsSuspended(QString reason)
{
    m_connectionsSuspended       = true;
    m_connectionsSuspendedReason = reason;
}

bool LinkManager::m_portAlreadyConnected(const QString& portName)
{
    QString searchPort = portName.trimmed();

    for (int i = 0; i < m_rgLinks.count(); i++) {
        SharedLinkConfigurationPtr linkConfig = m_rgLinks[i]->linkConfiguration();
        SerialConfiguration* serialConfig = qobject_cast<SerialConfiguration*>(linkConfig.get());
        if (serialConfig) {
            if (serialConfig->portName() == searchPort) {
                return true;
            }
        }
    }

    return false;
}

void LinkManager::m_updateAutoConnectLinks(void)
{    
//    qDebug()<<"void LinkManager::m_updateAutoConnectLinks(void)";

    if (m_connectionsSuspended || quavApp()->runningUnitTests()) { return; }

    QStringList               currentPorts;
    QList<QUAVSerialPortInfo> portList;

    portList = QUAVSerialPortInfo::availablePorts();

    // Iterate Comm Ports
    for (const QUAVSerialPortInfo& portInfo: portList) {

        //Save port name
        currentPorts << portInfo.systemLocation();

        QUAVSerialPortInfo::BoardType_t boardType;
        QString boardName;

        if (portInfo.getBoardInfo(boardType, boardName)) {
            if (portInfo.isBootloader()) {
//                qDebug()<<"Waiting for bootloader to finish"<<portInfo.systemLocation();
                continue;
            }

            if (m_portAlreadyConnected(portInfo.systemLocation()) || m_autoConnectRTKPort == portInfo.systemLocation())
            {}
            else if (!m_autoconnectPortWaitList.contains(portInfo.systemLocation()))
            {
                // We don't connect to the port the first time we see it. The ability to correctly detect whether we
                // are in the bootloader is flaky from a cross-platform standpoint. So by putting it on a wait list
                // and only connect on the second pass we leave enough time for the board to boot up.
//                qDebug()<<"Waiting for next autoconnect pass"<<portInfo.systemLocation();
                m_autoconnectPortWaitList[portInfo.systemLocation()] = 1;
            }
            else if (
                ++m_autoconnectPortWaitList[portInfo.systemLocation()] * m_autoconnectUpdateTimerMSecs > m_autoconnectConnectDelayMSecs
            ) {
                m_autoconnectPortWaitList.remove(portInfo.systemLocation());

                SerialConfiguration* pSerialConfig = nullptr;
                switch (boardType) {
                    case QUAVSerialPortInfo::BoardTypePixhawk:
                    {
                        if (m_autoConnectSettings->autoConnectPixhawk()->rawValue().toBool()) {
                            pSerialConfig = new SerialConfiguration(tr("%1 on %2 (AutoConnect)").arg(boardName).arg(portInfo.portName().trimmed()));
                            pSerialConfig->setUsbDirect(true);
                        }
                        break;
                    }
                    default:
                    {
                        qWarning()<<"Internal error";
                        continue;
                    }
                }

                if (pSerialConfig) {
                    pSerialConfig->setBaud(boardType == QUAVSerialPortInfo::BoardTypeSiKRadio ? 57600 : 115200);
                    pSerialConfig->setDynamic(true);
                    pSerialConfig->setPortName(portInfo.systemLocation());
                    pSerialConfig->setAutoConnect(true);

                    SharedLinkConfigurationPtr sharedConfig(pSerialConfig);
//                    qDebug()<<"void LinkManager::m_updateAutoConnectLinks(void) createConnectedLink";
                    createConnectedLink(sharedConfig, boardType == QUAVSerialPortInfo::BoardTypePX4Flow);
                } else {
//                    qDebug()<<"No New auto-connect port added: ";
                }

            }
        }
    }

}
