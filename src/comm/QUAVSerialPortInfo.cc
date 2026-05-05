#include "QUAVSerialPortInfo.h"
#include "JsonHelper.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include <iostream>

bool         QUAVSerialPortInfo::m_jsonLoaded                       = false;
const char*  QUAVSerialPortInfo::m_jsonFileTypeValue                = "USBBoardInfo";

const char*  QUAVSerialPortInfo::m_jsonBoardInfoKey                 = "boardInfo";
const char*  QUAVSerialPortInfo::m_jsonBoardDescriptionFallbackKey  = "boardDescriptionFallback";
const char*  QUAVSerialPortInfo::m_jsonBoardManufacturerFallbackKey = "boardManufacturerFallback";

const char* QUAVSerialPortInfo::m_jsonVendorIDKey                   = "vendorID";
const char* QUAVSerialPortInfo::m_jsonProductIDKey                  = "productID";
const char* QUAVSerialPortInfo::m_jsonBoardClassKey                 = "boardClass";

const char* QUAVSerialPortInfo::m_jsonNameKey                       = "name";
const char* QUAVSerialPortInfo::m_jsonRegExpKey                     = "regExp";
const char* QUAVSerialPortInfo::m_jsonAndroidOnlyKey                = "androidOnly";

const QUAVSerialPortInfo::BoardClassString2BoardType_t QUAVSerialPortInfo::m_rgBoardClass2BoardType[] = {
    { "Pixhawk",    QUAVSerialPortInfo::BoardTypePixhawk },
    { "PX4 Flow",   QUAVSerialPortInfo::BoardTypePX4Flow },
    { "RTK GPS",    QUAVSerialPortInfo::BoardTypeRTKGPS },
    { "SiK Radio",  QUAVSerialPortInfo::BoardTypeSiKRadio },
    { "OpenPilot",  QUAVSerialPortInfo::BoardTypeOpenPilot },
};

QList<QUAVSerialPortInfo::BoardInfo_t> QUAVSerialPortInfo::m_boardInfoList;
QList<QUAVSerialPortInfo::BoardRegExpFallback_t> QUAVSerialPortInfo::m_boardDescriptionFallbackList;
QList<QUAVSerialPortInfo::BoardRegExpFallback_t> QUAVSerialPortInfo::m_boardManufacturerFallbackList;

QUAVSerialPortInfo::QUAVSerialPortInfo(void): QSerialPortInfo() {}

QList<QUAVSerialPortInfo> QUAVSerialPortInfo::availablePorts(void)
{
    typedef QPair<quint16, quint16> VidPidPair_t;

    QList<QUAVSerialPortInfo>        list;
    QMap<VidPidPair_t, QStringList> seenSerialNumbers;

    for (QSerialPortInfo portInfo: QSerialPortInfo::availablePorts()) {
        if (!isSystemPort(&portInfo)) {
            if (portInfo.hasVendorIdentifier() && portInfo.hasProductIdentifier() && !portInfo.serialNumber().isEmpty() && portInfo.serialNumber() != "0") {
                VidPidPair_t vidPid(portInfo.vendorIdentifier(), portInfo.productIdentifier());
                if (seenSerialNumbers.contains(vidPid) && seenSerialNumbers[vidPid].contains(portInfo.serialNumber())) {
                    // Some boards are a composite USB device, with the first port being mavlink and the second something else. We only expose to first mavlink port.
                    // However internal NMEA devices can present like this, so dont skip anything with NMEA in description
                    if(!portInfo.description().contains("NMEA")) {  continue; }
                }
                seenSerialNumbers[vidPid].append(portInfo.serialNumber());
            }
            list << *((QUAVSerialPortInfo*)&portInfo);
        }
    }
    return list;
}

bool QUAVSerialPortInfo::getBoardInfo(QUAVSerialPortInfo::BoardType_t& boardType, QString& name) const
{
    boardType = BoardTypeUnknown;

    m_loadJsonData();

    if (isNull()) {
        return false;
    }

    for (int i=0; i<m_boardInfoList.count(); i++) {
        const BoardInfo_t& boardInfo = m_boardInfoList[i];

        if (vendorIdentifier() == boardInfo.vendorId && (productIdentifier() == boardInfo.productId || boardInfo.productId == 0)) {
            boardType = boardInfo.boardType;
            name = boardInfo.name;
            return true;
        }
    }

    if (boardType == BoardTypeUnknown) {
        // Fall back to port description matching and then manufactrure name matching

        for (int i=0; i<m_boardDescriptionFallbackList.count(); i++) {
            const BoardRegExpFallback_t& boardFallback = m_boardDescriptionFallbackList[i];

            if (description().contains(QRegExp(boardFallback.regExp, Qt::CaseInsensitive))) {
                boardType = boardFallback.boardType;
                name = m_boardTypeToString(boardType);
                return true;
            }
        }

        for (int i=0; i<m_boardManufacturerFallbackList.count(); i++) {
            const BoardRegExpFallback_t& boardFallback = m_boardManufacturerFallbackList[i];

            if (manufacturer().contains(QRegExp(boardFallback.regExp, Qt::CaseInsensitive))) {
                boardType = boardFallback.boardType;
                name = m_boardTypeToString(boardType);
                return true;
            }
        }
    }

    return false;
}

QString QUAVSerialPortInfo::m_boardTypeToString(BoardType_t boardType)
{
    QString unknown = QObject::tr("Unknown");
    switch (boardType) {
        case BoardTypePixhawk: return QObject::tr("Pixhawk");
        case BoardTypeSiKRadio: return QObject::tr("SiK Radio");
        case BoardTypePX4Flow: return QObject::tr("PX4 Flow");
        case BoardTypeOpenPilot: return QObject::tr("OpenPilot");
        case BoardTypeRTKGPS: return QObject::tr("RTK GPS");
        case BoardTypeUnknown:
        return unknown;
    }
    return unknown;
}

bool QUAVSerialPortInfo::isBootloader(void) const
{
    BoardType_t boardType;
    QString     name;

    if (getBoardInfo(boardType, name)) {
        // FIXME: Check SerialLink bootloade detect code which is different
        return boardType == BoardTypePixhawk && description().contains("BL");
    } else {
        return false;
    }
}

bool QUAVSerialPortInfo::isSystemPort(QSerialPortInfo* port)
{
    // Known operating system peripherals that are NEVER a peripheral
    // that we should connect to.

    // XXX Add Linux (LTE modems, etc) and Windows as needed
    // MAC OS

    if (port->systemLocation().contains("tty.MALS")
        || port->systemLocation().contains("tty.SOC")
        || port->systemLocation().contains("tty.Bluetooth-Incoming-Port")
        // We open these by their cu.usbserial and cu.usbmodem handles
        // already. We don't want to open them twice and conflict
        // with ourselves.
        || port->systemLocation().contains("tty.usbserial")
        || port->systemLocation().contains("tty.usbmodem")) {

        return true;
    }
    return false;
}

void QUAVSerialPortInfo::m_loadJsonData(void)
{
    if (m_jsonLoaded) {
        return;
    }
    m_jsonLoaded = true;

    QFile file(QStringLiteral(":/json/USBBoardInfo.json"));

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Unable to open board info json:" << file.errorString();
        return;
    }

    QByteArray  bytes = file.readAll();

    QJsonParseError jsonParseError;
    QJsonDocument   jsonDoc(QJsonDocument::fromJson(bytes, &jsonParseError));
    if (jsonParseError.error != QJsonParseError::NoError) {
        qWarning() << "Unable to parse board info json:" << jsonParseError.errorString();
        return;
    }
    QJsonObject json = jsonDoc.object();

    int fileVersion;
    QString errorString;
    if (!JsonHelper::validateInternalQGCJsonFile(json,
                                                 m_jsonFileTypeValue,    // expected file type
                                                 1,                     // minimum supported version
                                                 1,                     // maximum supported version
                                                 fileVersion,
                                                 errorString)) {
        qWarning() << errorString;
        return;
    }

    // Validate root object keys
    QList<JsonHelper::KeyValidateInfo> rootKeyInfoList = {
        { m_jsonBoardInfoKey,                    QJsonValue::Array, true },
        { m_jsonBoardDescriptionFallbackKey,     QJsonValue::Array, true },
        { m_jsonBoardManufacturerFallbackKey,    QJsonValue::Array, true },
    };
    if (!JsonHelper::validateKeys(json, rootKeyInfoList, errorString)) {
        qWarning() << errorString;
        return;
    }

    // Load board info used to detect known board from vendor/product id

    QList<JsonHelper::KeyValidateInfo> boardKeyInfoList = {
        { m_jsonVendorIDKey,     QJsonValue::Double, true },
        { m_jsonProductIDKey,    QJsonValue::Double, true },
        { m_jsonBoardClassKey,   QJsonValue::String, true },
        { m_jsonNameKey,         QJsonValue::String, true },
    };

    QJsonArray rgBoardInfo = json[m_jsonBoardInfoKey].toArray();
    for (int i=0; i<rgBoardInfo.count(); i++) {
        const QJsonValue& jsonValue = rgBoardInfo[i];
        if (!jsonValue.isObject()) {
            qWarning() << "Entry in boardInfo array is not object";
            return;
        }

        QJsonObject  boardObject = jsonValue.toObject();
        if (!JsonHelper::validateKeys(boardObject, boardKeyInfoList, errorString)) {
            qWarning() << errorString;
            return;
        }

        BoardInfo_t boardInfo;
        boardInfo.vendorId = boardObject[m_jsonVendorIDKey].toInt();
        boardInfo.productId = boardObject[m_jsonProductIDKey].toInt();
        boardInfo.name = boardObject[m_jsonNameKey].toString();
        boardInfo.boardType = m_boardClassStringToType(boardObject[m_jsonBoardClassKey].toString());

        if (boardInfo.boardType == BoardTypeUnknown) {
            qWarning() << "Bad board class" << boardObject[m_jsonBoardClassKey].toString();
            return;
        }

        m_boardInfoList.append(boardInfo);
    }

    // Load board fallback info used to detect known boards from description string match

    QList<JsonHelper::KeyValidateInfo> fallbackKeyInfoList = {
        { m_jsonRegExpKey,       QJsonValue::String, true },
        { m_jsonBoardClassKey,   QJsonValue::String, true },
        { m_jsonAndroidOnlyKey,  QJsonValue::Bool,   false },
    };

    QJsonArray rgBoardFallback = json[m_jsonBoardDescriptionFallbackKey].toArray();
    for (int i=0; i<rgBoardFallback.count(); i++) {
        const QJsonValue& jsonValue = rgBoardFallback[i];
        if (!jsonValue.isObject()) {
            qWarning() << "Entry in boardFallback array is not object";
            return;
        }

        QJsonObject  fallbackObject = jsonValue.toObject();
        if (!JsonHelper::validateKeys(fallbackObject, fallbackKeyInfoList, errorString)) {
            qWarning() << errorString;
            return;
        }

        BoardRegExpFallback_t boardFallback;
        boardFallback.regExp =      fallbackObject[m_jsonRegExpKey].toString();
        boardFallback.androidOnly = fallbackObject[m_jsonAndroidOnlyKey].toBool(false);
        boardFallback.boardType =   m_boardClassStringToType(fallbackObject[m_jsonBoardClassKey].toString());

        if (boardFallback.boardType == BoardTypeUnknown) {
            qWarning() << "Bad board class" << fallbackObject[m_jsonBoardClassKey].toString();
            return;
        }

        m_boardDescriptionFallbackList.append(boardFallback);
    }

    rgBoardFallback = json[m_jsonBoardManufacturerFallbackKey].toArray();
    for (int i=0; i<rgBoardFallback.count(); i++) {
        const QJsonValue& jsonValue = rgBoardFallback[i];
        if (!jsonValue.isObject()) {
            qWarning() << "Entry in boardFallback array is not object";
            return;
        }

        QJsonObject  fallbackObject = jsonValue.toObject();
        if (!JsonHelper::validateKeys(fallbackObject, fallbackKeyInfoList, errorString)) {
            qWarning() << errorString;
            return;
        }

        BoardRegExpFallback_t boardFallback;
        boardFallback.regExp =      fallbackObject[m_jsonRegExpKey].toString();
        boardFallback.androidOnly = fallbackObject[m_jsonAndroidOnlyKey].toBool(false);
        boardFallback.boardType =   m_boardClassStringToType(fallbackObject[m_jsonBoardClassKey].toString());

        if (boardFallback.boardType == BoardTypeUnknown) {
            qWarning() << "Bad board class" << fallbackObject[m_jsonBoardClassKey].toString();
            return;
        }

        m_boardManufacturerFallbackList.append(boardFallback);
    }
}

QUAVSerialPortInfo::BoardType_t QUAVSerialPortInfo::m_boardClassStringToType(const QString& boardClass)
{
    for (size_t j=0; j<sizeof(m_rgBoardClass2BoardType)/sizeof(m_rgBoardClass2BoardType[0]); j++) {
        if (boardClass == m_rgBoardClass2BoardType[j].classString) {
            return m_rgBoardClass2BoardType[j].boardType;
        }
    }
    return BoardTypeUnknown;
}

bool QUAVSerialPortInfo::canFlash(void) const
{
    BoardType_t boardType;
    QString     name;

    if (getBoardInfo(boardType, name)) {
        switch (boardType) {
            case QUAVSerialPortInfo::BoardTypePixhawk:
            case QUAVSerialPortInfo::BoardTypePX4Flow:
            case QUAVSerialPortInfo::BoardTypeSiKRadio: return true;
            default:                                    return false;
        }
    } else {
        return false;
    }
}
