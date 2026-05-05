#include "LinkConfiguration.h"

LinkConfiguration::LinkConfiguration(const QString& name)
    : m_name        (name)
    , m_dynamic     (false)
    , m_autoConnect (false)
    , m_highLatency (false)
{}

LinkConfiguration::LinkConfiguration(LinkConfiguration* copy)
{
    m_link        = copy->m_link;
    m_name        = copy->name();
    m_dynamic     = copy->isDynamic();
    m_autoConnect = copy->isAutoConnect();
    m_highLatency = copy->isHighLatency();
    Q_ASSERT(!m_name.isEmpty());
}

void LinkConfiguration::setName(const QString name)
{
    m_name = name;
    emit nameChanged(name);
}

