#pragma once

#include <QDateTime>
#include <QColor>
#include <QThread>

namespace QUAV
{
    /** @brief Returns the angle limited to -pi - pi */
    float limitAngleToPMPIf(double angle);

    class SLEEP : public QThread
    {
        Q_OBJECT
        public:
        using QThread::msleep;
    };
}
