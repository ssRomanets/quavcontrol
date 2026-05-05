#include "Bootloader.h"

#include <QFile>
#include <QSerialPortInfo>
#include <QDebug>
#include <QElapsedTimer>

#include "QUAV.h"

#include <iostream>

/// This class manages interactions with the bootloader
Bootloader::Bootloader(bool sikRadio, QObject* parent)
           : QObject(parent)
           , m_sikRadio(sikRadio)
{
}

bool Bootloader::open(const QString portName)
{
    m_port.setPortName(portName);
    m_port.setBaudRate(QSerialPort::Baud115200);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port.open(QIODevice::ReadWrite)) {
        m_errorString = tr("Open failed on port %1: %2").arg(portName, m_port.errorString());
        return false;
    }
    return true;
}


QString Bootloader::m_getNextLine(int timeoutMsecs)
{
    QString         line;
    QElapsedTimer   timeout;
    bool            foundCR = false;

    timeout.start();
    while (timeout.elapsed() < timeoutMsecs) {
        char oneChar;
        m_port.waitForReadyRead(100);
        if (m_port.read(&oneChar, 1) > 0) {
            if (oneChar == '\r') {
                foundCR = true;
                continue;
            } else if (oneChar == '\n' && foundCR) {
                return line;
            }
            line += oneChar;
        }
    }

    return QString();
}

bool Bootloader::getBoardInfo(uint32_t& bootloaderVersion, uint32_t& boardID, uint32_t& flashSize)
{
    if (m_sikRadio) {
        // Try sync to see if already in bootloader mode
        m_sync();
        if (m_inBootloaderMode) {
//            qDebug() << "Radio in bootloader mode already";
            if (!m_get3DRRadioBoardId(m_boardID)) {
                goto Error;
            }
        } else {
//            qDebug() << "Radio in normal mode";
            m_port.readAll();
            m_port.setBaudRate(QSerialPort::Baud57600);
            // Put radio into command mode
            m_write("+++");
            if (!m_port.waitForReadyRead(2000)) {
                m_errorString = tr("Unable to put radio into command mode +++");
                goto Error;
            }
            QByteArray bytes = m_port.readAll();
            if (!bytes.contains("OK")) {
                m_errorString = tr("Radio did not respond to command mode");
                goto Error;
            }

            // Use ATI2 command to get board id
            m_write("ATI2\r\n");
            QString echo = m_getNextLine(2000);
            if (echo.isEmpty() || echo != "ATI2") {
                m_errorString = tr("Radio did not respond to ATI2 command");
                goto Error;
            }
            QString boardIdStr = m_getNextLine(2000);
            bool ok = false;
            m_boardID = boardIdStr.toInt(&ok);
            if (boardIdStr.isEmpty() || !ok) {
                m_errorString = tr("Radio did not return board id");
                goto Error;
            }
        }
        bootloaderVersion   = 0;
        boardID             = m_boardID;
        flashSize           = 0;

        return true;
    } else {
        if (!m_sync()) {
            goto Error;
        }
        if (!m_protoGetDevice(INFO_BL_REV, m_bootloaderVersion)) {
            goto Error;
        }
        if (m_bootloaderVersion < BL_REV_MIN || m_bootloaderVersion > BL_REV_MAX) {
            m_errorString = tr("Found unsupported bootloader version: %1").arg(m_bootloaderVersion);
            goto Error;
        }
        if (!m_protoGetDevice(INFO_BOARD_ID, m_boardID)) {
            goto Error;
        }
        if (!m_protoGetDevice(INFO_FLASH_SIZE, m_boardFlashSize)) {
            qWarning() << m_errorString;
            goto Error;
        }

        // Older V2 boards have large flash space but silicon error which prevents it from being used. Bootloader v5 and above
        // will correctly account/report for this. Older bootloaders will not. Newer V2 board which support larger flash space are
        // reported as V3 board id.
        if (m_boardID == boardIDPX4FMUV2 && m_bootloaderVersion >= m_bootloaderVersionV2CorrectFlash && m_boardFlashSize > m_flashSizeSmall) {
            m_boardID = boardIDPX4FMUV3;
        }

        bootloaderVersion   = m_bootloaderVersion;
        boardID             = m_boardID;
        flashSize           = m_boardFlashSize;

        return true;
    }

Error:
//    qDebug() << "getBoardInfo failed:" << m_errorString;
    m_errorString.prepend(tr("Get Board Info: "));
    return false;
}

bool Bootloader::reboot(void)
{
    bool success;
    if (m_sikRadio && m_inBootloaderMode) {
//        qDebug()<<"reboot ATZ";
        m_port.readAll();
        success = m_write("ATZ\r\n");
    } else {
//        qDebug()<<"reboot";
        success = m_write(PROTO_BOOT) && m_write(PROTO_EOC);
    }
    m_port.flush();
    if (success) {
        QUAV::SLEEP::msleep(1000);
    }
    return success;
}

bool Bootloader::m_write(const char* data)
{
    return m_write((uint8_t*)data, qstrlen(data));
}

bool Bootloader::m_write(const uint8_t* data, qint64 maxSize)
{
    qint64 bytesWritten = m_port.write((const char*)data, maxSize);
    if (bytesWritten == -1) {
        m_errorString = tr("Write failed: %1").arg(m_port.errorString());
        qWarning() << m_errorString;
        return false;
    }
    if (bytesWritten != maxSize) {
        m_errorString = tr("Incorrect number of bytes returned for write: actual(%1) expected(%2)").arg(bytesWritten).arg(maxSize);
        qWarning() << m_errorString;
        return false;
    }

    return true;
}

bool Bootloader::m_write(const uint8_t byte)
{
    uint8_t buf[1] = {byte};
    return m_write(buf, 1);
}

bool Bootloader::m_read(uint8_t* data, qint64 cBytesExpected, int readTimeout)
{
    QElapsedTimer timeout;

    timeout.start();
    while (m_port.bytesAvailable() < cBytesExpected) {
        if (timeout.elapsed() > readTimeout) {
            m_errorString = tr("Timeout waiting for bytes to be available");
            return false;
        }
        m_port.waitForReadyRead(100);
    }

    qint64 bytesRead;
    bytesRead = m_port.read((char *)data, cBytesExpected);

    if (bytesRead != cBytesExpected) {
        m_errorString = tr("Read failed: error: %1").arg(m_port.errorString());
        return false;
    }

    return true;
}

/// Read a PROTO_SYNC command response from the bootloader
///     @param responseTimeout Msecs to wait for response bytes to become available on port
bool Bootloader::m_getCommandResponse(int responseTimeout)
{
    uint8_t response[2];

    if (!m_read(response, 2, responseTimeout)) {
        m_errorString.prepend(tr("Get Command Response: "));
        return false;
    }

    // Make sure we get a good sync response
    if (response[0] != PROTO_INSYNC) {
        m_errorString = tr("Invalid sync response: 0x%1 0x%2").arg(response[0], 2, 16, QLatin1Char('0')).arg(response[1], 2, 16, QLatin1Char('0'));
        return false;
    } else if (response[0] == PROTO_INSYNC && response[1] == PROTO_BAD_SILICON_REV) {
        m_errorString = tr("This board is using a microcontroller with faulty silicon and an incorrect configuration and should be put out of service.");
        return false;
    } else if (response[1] != PROTO_OK) {
        QString responseCode = tr("Unknown response code");
        if (response[1] == PROTO_FAILED) {
            responseCode = "PROTO_FAILED";
        } else if (response[1] == PROTO_INVALID) {
            responseCode = "PROTO_INVALID";
        }
        m_errorString = tr("Command failed: 0x%1 (%2)").arg(response[1], 2, 16, QLatin1Char('0')).arg(responseCode);
        return false;
    }

    return true;
}

/// Send a PROTO_GET_DEVICE command to retrieve a value from the PX4 bootloader
///     @param param Value to retrieve using INFO_BOARD_* enums
///     @param value Returned value
bool Bootloader::m_protoGetDevice(uint8_t param, uint32_t& value)
{
    uint8_t buf[3] = { PROTO_GET_DEVICE, param, PROTO_EOC };

    if (!m_write(buf, sizeof(buf))) {
        goto Error;
    }
    if (!m_read((uint8_t*)&value, sizeof(value))) {
        goto Error;
    }
    if (!m_getCommandResponse()) {
        goto Error;
    }

    return true;

Error:
    m_errorString.prepend(tr("Get Device: "));
    return false;
}

/// Send a command to the bootloader
///     @param cmd Command to send using PROTO_* enums
/// @return true: Command sent and valid sync response returned
bool Bootloader::m_sendCommand(const uint8_t cmd, int responseTimeout)
{
    uint8_t buf[2] = { cmd, PROTO_EOC };

    if (!m_write(buf, 2)) {
        goto Error;
    }
    m_port.flush();

    if (!m_getCommandResponse(responseTimeout)) {
        goto Error;
    }

    return true;

Error:
    m_errorString.prepend(tr("Send Command: "));
    return false;
}

bool Bootloader::m_syncWorker(void)
{
    // Send sync command
    if (m_sendCommand(PROTO_GET_SYNC)) {
        m_inBootloaderMode = true;
        return true;
    } else {
        m_errorString.prepend("Sync: ");
        return false;
    }
}

bool Bootloader::m_sync(void)
{
    // Sometimes getting sync is flaky, try 3 times
    m_port.readAll();
    bool success = false;
    for (int i=0; i<3; i++) {
        success = m_syncWorker();

        if (success) {
            return true;
        }
    }
    return success;
}

bool Bootloader::m_get3DRRadioBoardId(uint32_t& boardID)
{
    uint8_t buf[2] = { PROTO_GET_DEVICE, PROTO_EOC };

    if (!m_write(buf, sizeof(buf))) {
        goto Error;
    }
    m_port.flush();

    if (!m_read((uint8_t*)buf, 2)) {
        goto Error;
    }
    if (!m_getCommandResponse()) {
        goto Error;
    }

    boardID = buf[0];

    m_bootloaderVersion = 0;
    m_boardFlashSize = 0;

    return true;

Error:
    m_errorString.prepend(tr("Get Board Id: "));
    return false;
}
