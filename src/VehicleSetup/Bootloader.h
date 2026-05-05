
#pragma once

#include <QElapsedTimer>
#include <QSerialPort>

#include <stdint.h>

/// Bootloader Utility routines. Works with PX4 and 3DR Radio bootloaders.
class Bootloader : public QObject
{
    Q_OBJECT

public:
    explicit Bootloader(bool sikRadio, QObject* parent = 0);

    QString errorString(void) { return m_errorString;}

    bool open (const QString portName);
    void close (void) {m_port.close(); }
    bool getBoardInfo (uint32_t& bootloaderVersion, uint32_t& boardID, uint32_t& flashSize);
    bool reboot (void);

    static const int boardIDPX4Flow      = 6;
    static const int boardIDSiKRadio1000 = 70;
    static const int boardIDSiKRadio1060 = 80;

    static const int boardIDPX4FMUV2 = 9;
    static const int boardIDPX4FMUV3 = 255;

private:
    bool    m_sync               (void);
    bool    m_syncWorker         (void);
    bool    m_write              (const uint8_t* data, qint64 maxSize);
    bool    m_write              (const uint8_t byte);
    bool    m_write              (const char* data);
    bool    m_read               (uint8_t* data, qint64 cBytesExpected, int readTimeout = m_readTimeout);
    bool    m_sendCommand        (uint8_t cmd, const int responseTimeout = m_responseTimeout);
    bool    m_getCommandResponse (const int responseTimeout = m_responseTimeout);
    bool    m_protoGetDevice     (uint8_t param, uint32_t& value);
    QString m_getNextLine        (int timeoutMsecs);
    bool    m_get3DRRadioBoardId (uint32_t& boardID);

    QSerialPort m_port;
    bool        m_sikRadio           = false;
    bool        m_inBootloaderMode   = false;
    uint32_t    m_boardID            = 0;
    uint32_t    m_boardFlashSize     = 0;
    uint32_t    m_bootloaderVersion = 0;
    QString     m_errorString;

    enum {
        // protocol bytes
        PROTO_INSYNC          = 0x12,
        PROTO_BAD_SILICON_REV = 0x14,
        PROTO_EOC             = 0x20,

        // Reply bytes
        PROTO_OK              = 0x10,
        PROTO_FAILED          = 0x11,
        PROTO_INVALID         = 0x13,

        // Command bytes
        PROTO_GET_SYNC        = 0x21,
        PROTO_GET_DEVICE      = 0x22,
        PROTO_GHIP_ERASE      = 0x23,
        PROTO_LOAD_ADDRESS    = 0x24,
        PROTO_PROG_MULTI      = 0x27,
        PROTO_GET_CRC         = 0x29,
        PROTO_BOOT            = 0x30,

        // Command bytes - Rev 2 boootloader only
        PROTO_CHIP_VERIFY     = 0x24,
        PROTO_READ_MULTI      = 0x28,

        INFO_BL_REV           = 1,
        BL_REV_MIN            = 2,
        BL_REV_MAX            = 5,
        INFO_BOARD_ID         = 2,
        INFO_BOARD_REV        = 3,
        INFO_FLASH_SIZE       = 4,

        PROG_MULTI_MAX        = 64,
        READ_MULTI_MAX      = 0x28,
    };

    static const int m_readTimeout                      = 2000;
    static const int m_responseTimeout                  = 2000;
    static const int m_flashSizeSmall                   = 1032192;
    static const int m_bootloaderVersionV2CorrectFlash = 5;
};
