#include "Vehicle.h"
#include "VehicleLinkManager.h"
#include "comm/LinkManager.h"
#include "QUAVApplication.h"

VehicleLinkManager::VehicleLinkManager(Vehicle* vehicle)
                  : QObject(vehicle)
                  , m_vehicle(vehicle)
                  , m_linkMgr(quavApp()->toolbox()->linkManager())
{

}

int VehicleLinkManager::m_containsLinkIndex  (LinkInterface* link)
{
    for (int i=0; i < m_rgLinkInfo.count(); i++) {
        if (m_rgLinkInfo[i].link.get() == link) {
            return i;
        }
    }
    return -1;
}

bool VehicleLinkManager::m_updatePrimaryLink (void)
{
    SharedLinkInterfacePtr primaryLink = m_primaryLink.lock();
    int linkIndex = m_containsLinkIndex(primaryLink.get());
    if (linkIndex != -1 && !m_rgLinkInfo[linkIndex].commLost && !primaryLink->linkConfiguration()->isHighLatency()) {
        // Current priority link is still valid
        return false;
    }

    SharedLinkInterfacePtr bestActivePrimaryLink = m_bestActivePrimaryLink();

    if (linkIndex != -1 && !bestActivePrimaryLink) {
        // Nothing better available, leave things set to current primary link
        return false;
    } else {
        if (bestActivePrimaryLink != primaryLink) {
            m_primaryLink = bestActivePrimaryLink;
            return true;
        } else {
            return false;
        }
    }
}

SharedLinkInterfacePtr VehicleLinkManager::m_bestActivePrimaryLink(void)
{
    // Next best is normal latency link
    for (const LinkInfo_t& linkInfo: m_rgLinkInfo) {
        if (!linkInfo.commLost) {
            SharedLinkInterfacePtr     link   = linkInfo.link;
            SharedLinkConfigurationPtr config = link->linkConfiguration();
            if (config && !config->isHighLatency()) { return link; }
        }
    }

    // Last possible choice is a high latency link
    SharedLinkInterfacePtr link = m_primaryLink.lock();
    if (link && link->linkConfiguration()->isHighLatency()) {
        // Best choice continues to be the current high latency link
        return link;
    }   else {
        // Pick any high latency link if one exists
        for (const LinkInfo_t& linkInfo: m_rgLinkInfo) {
            if (!linkInfo.commLost) {
                SharedLinkInterfacePtr     link   = linkInfo.link;
                SharedLinkConfigurationPtr config = link->linkConfiguration();
                if (config && config->isHighLatency()) {
                    return link;
                }
            }
        }
    }

    return {};
}

void VehicleLinkManager::m_addLink(LinkInterface* link)
{
    if (m_containsLinkIndex(link) != -1) {
        qWarning() << "_addLink call with link which is already in the list";
        return;
    } else {
        SharedLinkInterfacePtr sharedLink = m_linkMgr->sharedLinkInterfacePointerForLink(link);
        if (!sharedLink) {
//            qDebug()<<"_addLink stale link"<<(void*)link;
        }
//        qDebug()<<"m_addLink"<<link->linkConfiguration()->name()<<QString("%1").arg((qulonglong)link, 0, 16);

        link->addVehicleReference();

        LinkInfo_t linkInfo;
        linkInfo.link = sharedLink;
        m_rgLinkInfo.append(linkInfo);

        m_updatePrimaryLink();
        connect(link, &LinkInterface::disconnected, this, &VehicleLinkManager::m_linkDisconnected);
    }
}

void VehicleLinkManager::m_removeLink(LinkInterface* link)
{
    int linkIndex = m_containsLinkIndex(link);

    if (linkIndex == -1) {
//        qWarning()<<"m_removeLink call with link which is already in the list";
        return;
    } else {
//        qDebug()<<"m_removeLink"<<QString("%1").arg((qulonglong)link, 0, 16);

        if (link == m_primaryLink.lock().get()) {
            m_primaryLink.reset();
        }

        disconnect(link, &LinkInterface::disconnected, this, &VehicleLinkManager::m_linkDisconnected);
        link->removeVehicleReference();
        m_rgLinkInfo.removeAt(linkIndex);
    }
}

void VehicleLinkManager::m_linkDisconnected(void)
{
//    qDebug()<<"m_linkDisconnected linkCount"<<m_rgLinkInfo.count();

    LinkInterface* link = qobject_cast<LinkInterface*>(sender());
    if (link) {
        m_removeLink(link);
        if (m_rgLinkInfo.count() == 0) {
//            qDebug()<<"All links removed. Closing down Vehicle.";
            emit allLinksRemoved (m_vehicle);
        }
    }
}

