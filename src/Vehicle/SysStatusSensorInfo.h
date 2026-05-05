#pragma once

#include "comm/QUAVMAVLink.h"

#include <QObject>

/// Class which represents sensor info from the SYS_STATUS mavlink message
class SysStatusSensorInfo : public QObject
{
    Q_OBJECT

public:
    SysStatusSensorInfo(QObject* parent = nullptr);

    void update (const mavlink_sys_status_t& sysStatus);
};
