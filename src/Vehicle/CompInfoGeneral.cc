#include "JsonHelper.h"
#include "CompInfoGeneral.h"
#include "Vehicle.h"

#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonArray>

const char* CompInfoGeneral::m_jsonMetadataTypesKey = "metadataTypes";

CompInfoGeneral::CompInfoGeneral(uint8_t compId, Vehicle* vehicle, QObject* parent)
    :CompInfo(COMP_METADATA_TYPE_GENERAL, compId, vehicle, parent)
{
}

void CompInfoGeneral::setUris(CompInfo& compInfo) const
{
    const auto& metadataTypeIter = m_supportedTypes.constFind(compInfo.type);
    if (metadataTypeIter == m_supportedTypes.constEnd()) {
        compInfo.m_uris = {};
    } else {
        compInfo.m_uris = *metadataTypeIter;
    }
}

void CompInfoGeneral::setJson(const QString& metadataJsonFileName)
{
//    qDebug()<<"void CompInfoGeneral::setJson(const QString& metadataJsonFileName)";

    if (metadataJsonFileName.isEmpty()) { return;}

    QString       errorString;
    QJsonDocument jsonDoc;

    if (!JsonHelper::isJsonFile(metadataJsonFileName, jsonDoc, errorString)) {
        qWarning() << "Metadata json file open failed: compid:" << compId << errorString;
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();

    QList<JsonHelper::KeyValidateInfo> keyInfoList = {
        {JsonHelper::jsonVersionKey, QJsonValue::Double, true}, {m_jsonMetadataTypesKey, QJsonValue::Array, true}
    };

    if (!JsonHelper::validateKeys(jsonObj, keyInfoList, errorString)) {
        qWarning() << "Metadata json validation failed: compid:" << compId << errorString;
        return;
    }

    int version = jsonObj[JsonHelper::jsonVersionKey].toInt();
    if (version != 1) {
        qWarning() << "Metadata json unsupported version" << version;
        return;
    }

    QJsonArray rgSupportedTypes = jsonObj[m_jsonMetadataTypesKey].toArray();
    for (QJsonValue typeValue : rgSupportedTypes) {
        int type = typeValue["type"].toInt(-1);
        if (type == -1) continue;

        Uris uris;
        uris.uriMetaData              = typeValue["uri"].toString();
        uris.crcMetaData              = typeValue["fileCrc"].toVariant().toLongLong();
        uris.crcMetaDataValid         = typeValue.toObject().contains("fileCrc");
        uris.uriMetaDataFallback      = typeValue["uriFallback"].toString();
        uris.crcMetaDataFallback      = typeValue["fileCrcFallback"].toVariant().toLongLong();
        uris.crcMetaDataFallbackValid = typeValue.toObject().contains("fileCrcFallback");
        uris.uriTranslation           = typeValue["translationUri"].toString();
        uris.uriTranslationFallback   = typeValue["translationUriFallback"].toString();

        if (uris.uriMetaData.isEmpty() || !uris.crcMetaDataValid) {
            // The CRC is optional for dynamically updated metadata, and once we want to support that this logic needs to be updated.
//            qDebug() << "Metadata missing fields: type:uri:crcValid" << type << uris.uriMetaData << uris.crcMetaDataValid;
            continue;
        }

        m_supportedTypes[(COMP_METADATA_TYPE)type] = uris;
//        qDebug() << "Metadata type : uri : crc" << type << uris.uriMetaData << uris.crcMetaData;
    }
}



