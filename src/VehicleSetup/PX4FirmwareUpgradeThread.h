#ifndef PX4FIRMWAREUPGRADETHREAD_H
#define PX4FIRMWAREUPGRADETHREAD_H

#include "comm/QUAVSerialPortInfo.h"
#include "Bootloader.h"

#include <QObject>
#include <QSerialPortInfo>
#include <QThread>
#include <QTimer>

class PX4FirmwareUpgradeThreadController;

/// @brief Used to run bootloader commands on a separate thread. These routines are mainly meant to to be called
///         internally by the PX4FirmwareUpgradeThreadController. Clients should call the various public methods
///         exposed by PX4FirmwareUpgradeThreadController.
class PX4FirmwareUpgradeThreadWorker : public QObject
{
    Q_OBJECT

public:
    PX4FirmwareUpgradeThreadWorker(PX4FirmwareUpgradeThreadController* controller);
    ~PX4FirmwareUpgradeThreadWorker();

signals:
    void foundBoard     (bool firstAttempt, const QUAVSerialPortInfo& portInfo, int boardType, QString boardName);
    void noBoardFound   (void);
    void boardGone      (void);
    void foundBoardInfo (int bootloaderVersion, int boardID, int flashSize);
    void error          (const QString& errorString);

private slots:
    void m_init               (void);
    void m_startFindBoardLoop (void);
    void m_findBoardOnce      (void);
    void m_cancel             (void);

private:
    bool m_findBoardFromPorts(QUAVSerialPortInfo& portInfo, QUAVSerialPortInfo::BoardType_t& boardType, QString& boardName);

    PX4FirmwareUpgradeThreadController* m_controller;

    Bootloader*                         m_bootloader = nullptr;
    QTimer*                             m_findBoardTimer = nullptr;
    bool                                m_foundBoard            = false;
    bool                                m_findBoardFirstAttempt = true;
    QUAVSerialPortInfo                  m_foundBoardPortInfo;
};

/// @brief Provides methods to interact with the bootloader. The commands themselves are signalled
///         across to PX4FirmwareUpgradeThreadWorker so that they run on the separate thread.
class PX4FirmwareUpgradeThreadController : public QObject
{
    Q_OBJECT

public:
    PX4FirmwareUpgradeThreadController(QObject* parent = nullptr);
    ~PX4FirmwareUpgradeThreadController(void);

    /// @brief Begins the process of searching for a supported board connected to any serial port. This will
    /// continue until cancelFind is called. Signals foundBoard and boardGone as boards come and go.
    void startFindBoardLoop(void);

    void cancel(void);

signals:
    void foundBoard     (bool firstAttempt, const QUAVSerialPortInfo& portInfo, int boardType, QString boardName);
    void noBoardFound   (void);
    void boardGone      (void);
    void foundBoardInfo (int bootloaderVersion, int boardID, int flashSize);
    void error          (const QString& errorString);

    // Internal signals to communicate with thread worker
    void m_initThreadWorker           (void);
    void m_startFindBoardLoopOnThread (void);
    void m_cancel                     (void);

private slots:
    void m_foundBoard (bool firstAttempt, const QUAVSerialPortInfo& portInfo, int type, QString name)
    {
        emit foundBoard(firstAttempt, portInfo, type, name);
    }
    void m_noBoardFound (void) {emit noBoardFound(); }
    void m_boardGone    (void) {emit boardGone();}
    void m_foundBoardInfo (int bootloaderVersion, int boardID, int flashSize)
    {
        emit foundBoardInfo (bootloaderVersion, boardID, flashSize);
    }
    void m_error (const QString& errorString) { emit error(errorString); }

private:
    PX4FirmwareUpgradeThreadWorker* m_worker       = nullptr;
    QThread*                        m_workerThread = nullptr;
};

#endif // PX4FIRMWAREUPGRADETHREAD_H
