#pragma once

#include <QObject>
#include <QTimer>
#include <QDebug>
#include <QElapsedTimer>

#include "comm/QUAVMAVLink.h"
#include "comm/LinkInterface.h"

class Vehicle;
class LinkManager;

class VehicleLinkManager : public QObject
{
    Q_OBJECT

    friend class Vehicle;

public:
    VehicleLinkManager(Vehicle* vehicle);

    WeakLinkInterfacePtr primaryLink (void) { return m_primaryLink;}

signals:
    void allLinksRemoved (Vehicle* vehicle);

private:
    int                    m_containsLinkIndex     (LinkInterface* link);
    void                   m_addLink               (LinkInterface* link);
    void                   m_removeLink            (LinkInterface* link);
    void                   m_linkDisconnected      (void);
    bool                   m_updatePrimaryLink     (void);
    SharedLinkInterfacePtr m_bestActivePrimaryLink (void);

    typedef struct LinkInfo {
        SharedLinkInterfacePtr link;
        bool                   commLost = false;
        QElapsedTimer          heartbeatElapsedTimer;
    } LinkInfo_t;

    Vehicle*             m_vehicle = nullptr;
    LinkManager*         m_linkMgr = nullptr;
    QList<LinkInfo_t>    m_rgLinkInfo;
    WeakLinkInterfacePtr m_primaryLink;
};






