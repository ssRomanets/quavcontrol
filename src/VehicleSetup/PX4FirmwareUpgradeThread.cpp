#include "PX4FirmwareUpgradeThread.h"
#include "iostream"

PX4FirmwareUpgradeThreadWorker::PX4FirmwareUpgradeThreadWorker(PX4FirmwareUpgradeThreadController* controller)
                              : m_controller(controller)
{
    connect(m_controller, &PX4FirmwareUpgradeThreadController::m_initThreadWorker,
            this, &PX4FirmwareUpgradeThreadWorker::m_init);
    connect(m_controller, &PX4FirmwareUpgradeThreadController::m_startFindBoardLoopOnThread,
            this, &PX4FirmwareUpgradeThreadWorker::m_startFindBoardLoop);
    connect(m_controller, &PX4FirmwareUpgradeThreadController::m_cancel,
            this, &PX4FirmwareUpgradeThreadWorker::m_cancel);
}

PX4FirmwareUpgradeThreadWorker::~PX4FirmwareUpgradeThreadWorker()
{
}

void PX4FirmwareUpgradeThreadWorker::m_init(void)
{
    // We create the timers here so that they are on the right thread
    m_findBoardTimer = new QTimer(this);
    m_findBoardTimer->setSingleShot(true);
    m_findBoardTimer->setInterval(500);
    connect(m_findBoardTimer, &QTimer::timeout, this, &PX4FirmwareUpgradeThreadWorker::m_findBoardOnce);
}

void PX4FirmwareUpgradeThreadWorker::m_cancel(void)
{
//    qDebug()<<"m_cancel";
    if (m_bootloader) {
        m_bootloader->reboot();
        m_bootloader->close();
        m_bootloader->deleteLater();
        m_bootloader = nullptr;
    }
}

void PX4FirmwareUpgradeThreadWorker::m_startFindBoardLoop(void)
{
    m_foundBoard = false;
    m_findBoardFirstAttempt = true;
    m_findBoardOnce();
}

void PX4FirmwareUpgradeThreadWorker::m_findBoardOnce(void)
{
    QUAVSerialPortInfo              portInfo;
    QUAVSerialPortInfo::BoardType_t boardType;
    QString                         boardName;

    if (m_findBoardFromPorts(portInfo, boardType, boardName)) {
        if (!m_foundBoard) {
            m_foundBoard = true;
            m_foundBoardPortInfo = portInfo;
            emit foundBoard(m_findBoardFirstAttempt, portInfo, boardType, boardName);

            if (!m_findBoardFirstAttempt) {
                m_bootloader = new Bootloader(boardType == QUAVSerialPortInfo::BoardTypeSiKRadio, this);

                if (m_bootloader->open(portInfo.portName())) {
                    uint32_t bootloaderVersion;
                    uint32_t boardId;
                    uint32_t flashSize;

                    if (m_bootloader->getBoardInfo(bootloaderVersion, boardId, flashSize)) {
                        emit foundBoardInfo(bootloaderVersion, boardId, flashSize);
                    } else {
                        emit error(m_bootloader->errorString());
                    }
                } else {
                    emit error(m_bootloader->errorString());
                }
                return;
            }
        }
    } else {
        if (m_foundBoard) {
            m_foundBoard = false;
//            qDebug()<<"Board gone";
            emit boardGone();
        } else if (m_findBoardFirstAttempt) {
            emit noBoardFound();
        }
    }

    m_findBoardFirstAttempt = false;
    m_findBoardTimer->start();
}

bool PX4FirmwareUpgradeThreadWorker::m_findBoardFromPorts(
    QUAVSerialPortInfo& portInfo,
    QUAVSerialPortInfo::BoardType_t& boardType,
    QString& boardName
)
{
    for (const QUAVSerialPortInfo& info: QUAVSerialPortInfo::availablePorts()) {
        info.getBoardInfo(boardType, boardName);

        if (info.canFlash()) {
            portInfo = info;
            return true;
        }
    }
    return false;
}

PX4FirmwareUpgradeThreadController::PX4FirmwareUpgradeThreadController(QObject* parent)
                                  : QObject(parent)
{
    m_worker = new PX4FirmwareUpgradeThreadWorker(this);
    m_workerThread = new QThread(this);
    m_worker->moveToThread(m_workerThread);

    connect(m_worker, &PX4FirmwareUpgradeThreadWorker::foundBoard, this, &PX4FirmwareUpgradeThreadController::m_foundBoard);
    connect(m_worker, &PX4FirmwareUpgradeThreadWorker::noBoardFound, this, &PX4FirmwareUpgradeThreadController::m_noBoardFound);
    connect(m_worker, &PX4FirmwareUpgradeThreadWorker::boardGone, this, &PX4FirmwareUpgradeThreadController::m_boardGone);
    connect(m_worker, &PX4FirmwareUpgradeThreadWorker::foundBoardInfo, this, &PX4FirmwareUpgradeThreadController::m_foundBoardInfo);
    connect(m_worker, &PX4FirmwareUpgradeThreadWorker::error, this, &PX4FirmwareUpgradeThreadController::m_error);

    m_workerThread->start();
    emit m_initThreadWorker();
}

PX4FirmwareUpgradeThreadController::~PX4FirmwareUpgradeThreadController()
{
    m_workerThread->quit();
    m_workerThread->wait();

    delete m_workerThread;
}

void PX4FirmwareUpgradeThreadController::startFindBoardLoop(void)
{
    emit m_startFindBoardLoopOnThread();
}

void PX4FirmwareUpgradeThreadController::cancel(void)
{
    emit m_cancel();
}
