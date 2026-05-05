#pragma once

#include "AutoConnectSettings.h"
#include "LinkInterface.h"
#include "QUAVToolbox.h"
#include "MAVLinkProtocol.h"
#include "QUAVApplication.h"

#include <QTimer>

class LinkManager : public QUAVTool
{
    Q_OBJECT

public:
    LinkManager(QUAVApplication* app, QUAVToolbox* toolbox);
    ~LinkManager();

    QList<SharedLinkInterfacePtr> links (void) { return m_rgLinks;}
    bool                          mavlinkSupportForwardingEnabled (void) { return m_mavlinkSupportForwardingEnabled; }

    /// Sets the flag to suspend the all new connections
    ///     @param reason User visible reason to suspend connections
    void setConnectionsSuspended(QString reason);

    /// Sets the flag to allow new connections to be made
    void setConnectionsAllowed(void) {m_connectionsSuspended = false;}

    /// Creates, connects (and adds) a link  based on the given configuration instance.
    bool createConnectedLink(SharedLinkConfigurationPtr& config, bool isPX4Flow = false);

    /// Returns pointer to the mavlink forwarding link, or nullptr if it does not exist
    SharedLinkInterfacePtr mavlinkForwardingLink();

    /// Returns pointer to the mavlink support forwarding link, or nullptr if it does not exist
    SharedLinkInterfacePtr mavlinkForwardingSupportLink();

    void disconnectAll(void);

    // Override from QUAVTool
    virtual void setToolbox(QUAVToolbox* toolbox);

    static  constexpr uint8_t invalidMavlinkChannel(void) { return std::numeric_limits<uint8_t>::max();}

    /// Allocates a mavlink channel for use
    /// @return Mavlink channel index, invalidMavlinkChannel() for no channels available
    uint8_t allocateMavlinkChannel(void);
    void freeMavlinkChannel(uint8_t channel);

    /// If you are going to hold a reference to a LinkInterface* in your object you must reference count it
    /// by using this method to get access to the shared pointer.
    SharedLinkInterfacePtr sharedLinkInterfacePointerForLink(LinkInterface* link, bool ignoreNull = false);

    bool containsLink(LinkInterface* link);

private slots:
    void m_linkDisconnected (void);

private:
    void m_updateAutoConnectLinks(void);

    bool m_portAlreadyConnected (const QString& portName);

    bool      m_connectionsSuspended;
    QString   m_connectionsSuspendedReason;
    QTimer    m_portListTimer;
    uint32_t  m_mavlinkChannelUsedBitMask;

    AutoConnectSettings*          m_autoConnectSettings;
    MAVLinkProtocol*              m_mavlinkProtocol;

    QList<SharedLinkInterfacePtr> m_rgLinks;
    QString                       m_autoConnectRTKPort;

    QMap<QString, int>            m_autoconnectPortWaitList;

    static const char* m_mavlinkForwardingLinkName;
    static const char* m_mavlinkForwardingSupportLinkName;
    static const int   m_autoconnectUpdateTimerMSecs;
    static const int   m_autoconnectConnectDelayMSecs;
    bool               m_mavlinkSupportForwardingEnabled = false;
};
