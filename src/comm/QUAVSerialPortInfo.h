#pragma once

#include "qserialportinfo.h"

/// QUAV's version of Qt QSerialPortInfo. It provides additional information about board types that QUAV cares about.
class QUAVSerialPortInfo : public QSerialPortInfo
{
public:
    typedef enum {
        BoardTypePixhawk,
        BoardTypeSiKRadio,
        BoardTypePX4Flow,
        BoardTypeOpenPilot,
        BoardTypeRTKGPS,
        BoardTypeUnknown
    } BoardType_t;

    QUAVSerialPortInfo(void);

    static QList<QUAVSerialPortInfo> availablePorts(void);
    bool getBoardInfo(BoardType_t& boardType, QString& name) const;

    /// @return true: we can flash this board type
    bool canFlash(void) const;

    /// @return true: Board is currently in bootloader
    bool isBootloader(void) const;

    /// @return true: Port is a system port and not an autopilot
    static bool isSystemPort(QSerialPortInfo* port);

private:
    typedef struct {
        const char* classString;
        BoardType_t boardType;
    } BoardClassString2BoardType_t;

    typedef struct {
        int vendorId;
        int productId;
        BoardType_t boardType;
        QString name;
    } BoardInfo_t;

    typedef struct {
        QString regExp;
        BoardType_t boardType;
        bool androidOnly;
    } BoardRegExpFallback_t;

    static void m_loadJsonData(void);
    static BoardType_t m_boardClassStringToType(const QString& boardClass);
    static QString m_boardTypeToString(BoardType_t boardType);

    static bool        m_jsonLoaded;
    static const char* m_jsonFileTypeValue;

    static const char* m_jsonBoardInfoKey;
    static const char* m_jsonBoardDescriptionFallbackKey;
    static const char* m_jsonBoardManufacturerFallbackKey;

    static const char* m_jsonVendorIDKey;
    static const char* m_jsonProductIDKey;
    static const char* m_jsonBoardClassKey;

    static const char* m_jsonNameKey;
    static const char* m_jsonRegExpKey;
    static const char* m_jsonAndroidOnlyKey;

    static const BoardClassString2BoardType_t m_rgBoardClass2BoardType[BoardTypeUnknown];
    static QList<BoardInfo_t>                 m_boardInfoList;
    static QList<BoardRegExpFallback_t>       m_boardDescriptionFallbackList;
    static QList<BoardRegExpFallback_t>       m_boardManufacturerFallbackList;
};




