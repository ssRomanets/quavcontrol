#include <QtQml/QQmlEngine>

#include "LinkManager.h"
#include "LinkInterface.h"
#include "QUAVApplication.h"

// The LinkManager is only forward declared in the header, so the static_assert is here instead.
static_assert(
    LinkManager::invalidMavlinkChannel() == std::numeric_limits<uint8_t>::max(),
    "update LinkInterface::m_mavlinkChannel"
);

LinkInterface::LinkInterface(SharedLinkConfigurationPtr& config, bool isPX4Flow)
             : QThread(0)
             , m_config(config)
             , m_isPX4Flow(isPX4Flow)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qRegisterMetaType<LinkInterface*>("LinkInterface*");

    // This will cause the writeBytes calls to end up on the thread of the link
    QObject::connect(this, &LinkInterface::m_invokeWriteBytes, this, &LinkInterface::m_writeBytes);
}

LinkInterface::~LinkInterface() {  m_config.reset();}

uint8_t LinkInterface::mavlinkChannel(void) const
{
    if (!mavlinkChannelIsSet()) {
        qWarning()<<"mavlinkChannel isSet() == false";
    }
    return m_mavlinkChannel;
}

bool LinkInterface::mavlinkChannelIsSet(void) const { return (LinkManager::invalidMavlinkChannel() != m_mavlinkChannel); }

bool LinkInterface::m_allocateMavlinkChannel()
{
    // should only be called by the LinkManager during setup
    Q_ASSERT(!mavlinkChannelIsSet());
    if (mavlinkChannelIsSet()) {
        qWarning() << "_allocateMavlinkChannel already have " << m_mavlinkChannel;
        return true;
    }

    auto mgr = quavApp()->toolbox()->linkManager();
    m_mavlinkChannel = mgr->allocateMavlinkChannel();
    if (!mavlinkChannelIsSet()) {
        qWarning() << "m_allocateMavlinkChannel failed";
        return false;
    }

//    qDebug() << "m_allocateMavlinkChannel" << m_mavlinkChannel;
    return true;
}

void LinkInterface::m_freeMavlinkChannel()
{
//    qDebug()<<"m_freeMavlinkChannel"<<m_mavlinkChannel;
    if (LinkManager::invalidMavlinkChannel() == m_mavlinkChannel) { return; }

    auto mgr = quavApp()->toolbox()->linkManager();
    mgr->freeMavlinkChannel(m_mavlinkChannel);
    m_mavlinkChannel = LinkManager::invalidMavlinkChannel();
}

void LinkInterface::writeBytesThreadSafe(const char* bytes, int length)
{
    emit m_invokeWriteBytes(QByteArray(bytes, length));
}

void LinkInterface::addVehicleReference  (void)
{
    m_vehicleReferenceCount++;
}

void LinkInterface::removeVehicleReference (void)
{
    if (m_vehicleReferenceCount != 0) {
        m_vehicleReferenceCount--;
        if (m_vehicleReferenceCount == 0) {
            qWarning()<<"removeVehicleReference disconnect()";
           disconnect();
        }
    } else {
        qWarning()<<"removeVehicleReference called with no vehicle references";
    }
}

void LinkInterface::m_connectionRemoved(void)
{
    if (m_vehicleReferenceCount == 0) {
        // Since there are no vehicles on the link we can disconnect it right now
        disconnect();
    } else {}
}

