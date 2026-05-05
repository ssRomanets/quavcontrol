#pragma once

#include <QDateTime>
#include <QObject>

#include "LinkInterface.h"
#include "LinkManager.h"
#include "QUAVToolbox.h"
#include "QUAVMAVLink.h"
#include "QUAVApplication.h"
#include "QUAVTemporaryFile.h"

/**
 * @brief MAVLink micro air vehicle protocol reference implementation.
 *
 * MAVLink is a generic communication protocol for micro air vehicles.
 * for more information, please see the official website: https://mavlink.io
 **/
class MAVLinkProtocol : public QUAVTool
{
    Q_OBJECT

public:
    MAVLinkProtocol(QUAVApplication* app, QUAVToolbox* toolbox);
    ~MAVLinkProtocol();

    /** @brief Get the system id of this application */
    int getSystemId() const;
    /** @brief Get the component id of this application */
    int getComponentId();

    /** @brief Get the currently configured protocol version */
    unsigned getCurrentVersion() const { return m_current_version; };

    /**
     * Reset the counters for all metadata for this link.
     */
    virtual void resetMetadataforLink(LinkInterface* link);

    /// Set protocol version
    void setVersion(unsigned version);

    // Override from QUAVTool
    virtual void setToolbox(QUAVToolbox* toolbox);

public slots:
    /** @brief Receive bytes from a communication interface */
    void receiveBytes(LinkInterface* link, QByteArray b);

    /** @brief Log bytes sent from a communication interface */
    void logSentBytes(LinkInterface* link, QByteArray b);

protected:
    uint8_t  lastIndex            [256][256];
    uint8_t  firstMessage        [256][256];
    uint64_t totalReceiveCounter [MAVLINK_COMM_NUM_BUFFERS];
    uint64_t totalLossCounter    [MAVLINK_COMM_NUM_BUFFERS];
    uint64_t runningLossPercent  [MAVLINK_COMM_NUM_BUFFERS];

    mavlink_message_t m_message;
    mavlink_status_t  m_status;

    int      systemId;
    unsigned m_current_version;

signals:
    /// Heartbeat received on link
    void vehicleHeartbeatInfo(LinkInterface* link, int vehicleId, int componentId, int vehicleFirmwareType, int vehicleType);

    /** @brief Message received and directly copied via signal */
    void messageReceived(LinkInterface* link, mavlink_message_t message);

    /** @brief Emitted if a message from the protocol should reach the user */
    void protocolStatusMessage(const QString& title, const QString& message);

    /// Emitted when a temporary telemetry log file is ready for saving
    void saveTelemetryLog(QString tempLogFile);

private:
    bool m_closeLogFile (void);
    void m_startLogging (void);
    void m_stopLogging  (void);

    bool m_logSuspendError;
    bool m_logSuspendReply;
    bool m_vehicleWasArmed;

    QUAVTemporaryFile  m_tempLogFile;
    static const char* m_tempLogFileTemplate;
    static const char* m_logFileExtension;

    LinkManager* m_linkMgr;
};



