#pragma once

#include "comm/QUAVMAVLink.h"
#include <QMap>
#include <QObject>

class Vehicle;

class StandardModes : public QObject
{
    Q_OBJECT

public:
    struct Mode {
        QString name;
        uint8_t stabdardMode;
        bool advanced;
        bool cannotBeSet;
    };

    StandardModes(QObject* parent, Vehicle* vehicle);

    void request();

    bool supported() const {return m_hasModes;}

    QString flightMode(uint32_t custom_mode) const;

    void gotMessage(MAV_RESULT result, const mavlink_message_t& message);

signals:
    void requestCompleted();

private:
    void requestMode(int modelIndex);
    void ensureUniqueModeNames();

    Vehicle* const m_vehicle;

    bool                 m_requestActive{false};
    bool                 m_wantReset{false};
    QMap<uint32_t, Mode> m_nextModes;

    bool m_hasModes {false};

    QMap<uint32_t, Mode> m_modes;
};
