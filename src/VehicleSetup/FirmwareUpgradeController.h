#pragma once

#include "PX4FirmwareUpgradeThread.h"

#include <QObject>
#include <QUrl>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPixmap>
#include <QQuickItem>
#include <QSerialPort>

#include <stdint.h>

// Firmware Upgrade MVC Controller for FirmwareUpgrade.qml.
class FirmwareUpgradeController : public QObject
{
    Q_OBJECT

public:
    typedef enum {
        AutoPilotStackPX4 = 0,
        AutoPilotStackAPM,
        PX4FlowPX4,
        PX4FlowAPM,
        SiKRadio,
        SingleFirmwareMode
    } AutoPilotStackType_t;

    typedef enum {
        StableFirmware,
        BetaFirmware,
        DeveloperFirmware,
        CustomFirmware
    } FirmwareBuildType_t;

    typedef enum {
        CopterFirmware = 0,
        HeliFirmware,
        PlaneFirmware,
        RoverFirmware,
        SubFirmware,
        DefaultVehicleFirmware
    } FirmwareVehicleType_t;

    Q_ENUM(AutoPilotStackType_t)
    Q_ENUM(FirmwareBuildType_t)
    Q_ENUM(FirmwareVehicleType_t)

    FirmwareUpgradeController(void);
    ~FirmwareUpgradeController();

    Q_PROPERTY(QString boardType MEMBER m_boardTypeName NOTIFY boardFound)

    /// Starts searching for boards on the background thread
    Q_INVOKABLE void startBoardSearch(void); 

    /// Cancels whatever state the upgrade worker thread is in
    Q_INVOKABLE void cancel(void);

    /**
     * @brief Return a human friendly string of available boards
     *
     * @return availableBoardNames
     */
    Q_INVOKABLE QStringList availableBoardsName(void);

signals:
    void boardFound           (void);
    void showFirmwareSelectDlg (void);
    void noBoardFound         (void);
    void boardGone            (void);
    void error                (void);
    void signalDataTransit    (QString);

private slots:
    void m_foundBoard     (bool firstAttempt, const QUAVSerialPortInfo& portInfo, int boardType, QString boardName);
    void m_noBoardFound   (void);
    void m_boardGone      (void);
    void m_foundBoardInfo (int bootloaderVersion, int boardID, int flashSize);
    void m_error          (const QString& errorString);

private:
    void m_errorCancel (const QString& msg);

    /// Information which comes back from the bootloader
    bool m_bootloaderFound;
    uint32_t m_bootloaderVersion;
    uint32_t m_bootloaderBoardID;
    uint32_t m_bootloaderBoardFlashSize;


    /// @brief Thread controller which is used to run bootloader commands on separate thread
    PX4FirmwareUpgradeThreadController* m_threadController;

    QSerialPortInfo                 m_boardInfo;
    QUAVSerialPortInfo::BoardType_t m_boardType;
    QString                         m_boardTypeName;
};


