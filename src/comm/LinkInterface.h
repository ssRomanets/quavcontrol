#pragma once

#include <QObject>
#include <QThread>

#include "LinkConfiguration.h"

class LinkManager;

/**
* @brief The link interface defines the interface for all links used to communicate
* with the ground station application.
**/
class LinkInterface : public QThread
{
    Q_OBJECT

    friend class LinkManager;

public:
    virtual ~LinkInterface();

    Q_PROPERTY(bool isPX4Flow READ isPX4Flow CONSTANT)

    bool isPX4Flow(void) const { return m_isPX4Flow;}

    SharedLinkConfigurationPtr linkConfiguration(void) {return m_config;}

    Q_INVOKABLE virtual void disconnect (void) = 0;

    virtual bool isConnected (void) const = 0;
    virtual bool isLogReplay (void) { return false; }

    uint8_t mavlinkChannel      (void) const;
    bool    mavlinkChannelIsSet (void) const;

    bool decodedFirstMavlinkPacket (void) const { return m_decodedFirstMavlinkPacket; }
    bool    setDecodedFirstMavlinkPacket(bool decodedFirstMavlinkPacket)
    {
        return m_decodedFirstMavlinkPacket = decodedFirstMavlinkPacket;
    }

    void writeBytesThreadSafe   (const char* bytes, int length);
    void addVehicleReference    (void);
    void removeVehicleReference (void);

signals:
    void bytesReceived      (LinkInterface* link, QByteArray data);
    void bytesSent          (LinkInterface* link, QByteArray data);
    void disconnected       (void);
    void communicationError (const QString& title, const QString& error);
    void m_invokeWriteBytes (QByteArray);

protected:
    // Links are only created by LinkManager so constructor is not public
    LinkInterface(SharedLinkConfigurationPtr& config, bool isPX4Flow = false);

    void m_connectionRemoved(void);

    SharedLinkConfigurationPtr m_config;

    virtual bool m_allocateMavlinkChannel ();
    virtual void m_freeMavlinkChannel     ();

private slots:
    virtual void m_writeBytes(const QByteArray) = 0;

private:
    // connect is private since all links should be created through LinkManager::createConnectedLink calls
    virtual bool m_connect(void) = 0;

    uint8_t m_mavlinkChannel = std::numeric_limits<uint8_t>::max();
    bool    m_decodedFirstMavlinkPacket = false;
    bool    m_isPX4Flow                 = false;
    int     m_vehicleReferenceCount     = 0;
};

typedef std::shared_ptr<LinkInterface> SharedLinkInterfacePtr;
typedef std::weak_ptr<LinkInterface>   WeakLinkInterfacePtr;
