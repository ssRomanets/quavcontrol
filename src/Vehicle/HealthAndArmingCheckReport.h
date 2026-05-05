#pragma once

#include <QObject>

#include <libevents/libs/cpp/parse/health_and_arming_checks.h>

class HealthAndArmingCheckReport : public QObject
{
    Q_OBJECT

public:
    Q_PROPERTY(bool supported READ supported NOTIFY updated)

    HealthAndArmingCheckReport();
    virtual ~HealthAndArmingCheckReport();

    bool supported() const { return m_supported;}

    void update(uint8_t compid, const events::HealthAndArmingChecks::Results& results, int flightModeGroup);

signals:
    void updated();

private:
    bool m_supported {false};
};
