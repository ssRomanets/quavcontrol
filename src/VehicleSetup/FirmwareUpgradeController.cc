#include "FirmwareUpgradeController.h"
#include "QUAVApplication.h"
#include "QUAVToolbox.h"
#include "comm/LinkManager.h"
#include "Vehicle/MultiVehicleManager.h"
#include "Vehicle/Vehicle.h"
#include "Settings/SettingsManager.h"

#include "iostream"

FirmwareUpgradeController::FirmwareUpgradeController(void)
{
    qRegisterMetaType<QUAVSerialPortInfo>("QUAVSerialPortInfo");

    m_threadController = new PX4FirmwareUpgradeThreadController(this);
    Q_CHECK_PTR(m_threadController);

    connect(m_threadController, &PX4FirmwareUpgradeThreadController::foundBoard,     this, &FirmwareUpgradeController::m_foundBoard);
    connect(m_threadController, &PX4FirmwareUpgradeThreadController::noBoardFound,   this, &FirmwareUpgradeController::m_noBoardFound);
    connect(m_threadController, &PX4FirmwareUpgradeThreadController::boardGone,      this, &FirmwareUpgradeController::m_boardGone);
    connect(m_threadController, &PX4FirmwareUpgradeThreadController::foundBoardInfo, this, &FirmwareUpgradeController::m_foundBoardInfo);
    connect(m_threadController, &PX4FirmwareUpgradeThreadController::error,          this, &FirmwareUpgradeController::m_error);
}

FirmwareUpgradeController::~FirmwareUpgradeController(){
    quavApp()->toolbox()->linkManager()->setConnectionsAllowed();
}

void FirmwareUpgradeController::startBoardSearch(void)
{
    LinkManager* linkMgr = quavApp()->toolbox()->linkManager();
    linkMgr->setConnectionsSuspended(tr("Connect not allowed during Firmware Upgrade."));

    // FIXME: Why did we get here with active vehicle?
    if (!quavApp()->toolbox()->multiVehicleManager()->activeVehicle()) {
        // We have to disconnect any inactive links
        linkMgr->disconnectAll();
    }

    m_bootloaderFound = false;
    m_threadController->startFindBoardLoop();
}

void FirmwareUpgradeController::cancel(void)
{
    m_threadController->cancel();
}

QStringList FirmwareUpgradeController::availableBoardsName(void)
{
    QUAVSerialPortInfo::BoardType_t boardType;
    QString boardName;
    QStringList names;

    auto ports = QUAVSerialPortInfo::availablePorts();
    for (const auto& info : ports) {
        if (info.canFlash()) {
            info.getBoardInfo(boardType, boardName);
            names.append(boardName);
        }
    }
    return names;
}

void FirmwareUpgradeController::m_foundBoard(bool firstAttempt, const QUAVSerialPortInfo& info, int boardType, QString boardName)
{
    m_boardInfo     = info;
    m_boardType     = static_cast<QUAVSerialPortInfo::BoardType_t>(boardType);
    m_boardTypeName = boardName;

//    qDebug()<<m_boardType<<m_boardTypeName;
    emit boardFound();
}

void FirmwareUpgradeController::m_noBoardFound(void)
{
    emit noBoardFound();
}

void FirmwareUpgradeController::m_boardGone(void)
{
    emit boardGone();
}

void FirmwareUpgradeController::m_foundBoardInfo (int bootloaderVersion, int boardID, int flashSize)
{
    m_bootloaderFound          = true;
    m_bootloaderVersion        = static_cast<uint32_t>(bootloaderVersion);
    m_bootloaderBoardID        = static_cast<uint32_t>(boardID);
    m_bootloaderBoardFlashSize = static_cast<uint32_t>(flashSize);

    emit signalDataTransit(tr("Connected to bootloader:"));
    emit signalDataTransit(tr("Version: %1").arg(m_bootloaderVersion));
    emit signalDataTransit(tr("Board ID: %1").arg(m_bootloaderBoardID ));
    emit signalDataTransit(tr("Flash size: %1").arg(m_bootloaderBoardFlashSize));

    emit showFirmwareSelectDlg();
}

void FirmwareUpgradeController::m_error(const QString& errorString)
{
    m_errorCancel(QString("Error: %1").arg(errorString));
}

void FirmwareUpgradeController::m_errorCancel(const QString& msg)
{
    emit signalDataTransit(msg);
    emit signalDataTransit(tr("Upgrade cancelled"));
    emit signalDataTransit(tr("------------------------------------------"));
}
