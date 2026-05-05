#include "SysStatusSensorInfo.h"

#include <QDebug>

SysStatusSensorInfo::SysStatusSensorInfo(QObject* parent)
                : QObject(parent)
{

}

void SysStatusSensorInfo::update(const mavlink_sys_status_t& sysStatus)
{

}
