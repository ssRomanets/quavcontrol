#include "CompInfoParam.h"
#include "Vehicle.h"
#include "JsonHelper.h"
#include "FactSystem/FactMetaData.h"

const char* CompInfoParam::m_jsonParametersKey = "parameters";
const char* CompInfoParam::m_indexedNameTag = "{n}";

CompInfoParam::CompInfoParam(uint8_t compId, Vehicle* vehicle, QObject* parent)
    :CompInfo(COMP_METADATA_TYPE_PARAMETER, compId, vehicle, parent)
{

}

void CompInfoParam::setJson(const QString& metadataJsonFileName)
{
//    qDebug()<<"void CompInfoParam::setJson(const QString& metadataJsonFileName) "<< metadataJsonFileName;

    if (metadataJsonFileName.isEmpty()) {
        // This will fall back to using the old FirmwarePlugin mechanism for parameter meta data.
        // In this case paramter metadata is loaded through the _parameterMajorVersionKnown call which happens after parameter are downloaded
        return;
    }

    QString       errorString;
    QJsonDocument jsonDoc;

    m_noJsonMetadata = false;

    if (!JsonHelper::isJsonFile(metadataJsonFileName, jsonDoc, errorString)) {
        qWarning()<< "Metadata json file open failed: compid:" << compId << errorString;
    }
    QJsonObject jsonObj = jsonDoc.object();

    QList<JsonHelper::KeyValidateInfo> keyInfoList = {
        {JsonHelper::jsonVersionKey, QJsonValue::Double, true}, {m_jsonParametersKey, QJsonValue::Array, true}
    };

    if (!JsonHelper::validateKeys(jsonObj, keyInfoList, errorString)) {
        qWarning() << "Metadata json validation failed: compid:" << compId << errorString;
        return;
    }

    int version = jsonObj[JsonHelper::jsonVersionKey].toInt();
    if (version != -1) {
        qWarning() << "Metadata json unsupported version" << version;
        return;
    }

    QJsonArray rgParameters = jsonObj[m_jsonParametersKey].toArray();
    for (QJsonValue parameterValue: rgParameters) {
        QMap<QString, QString> emptyDefineMap;

        if (!parameterValue.isObject()) {
            qWarning() << "Metadata json read failed: compid:" << compId << "parameters array contains non-object";
            return;
        }

        FactMetaData* newMetaData = FactMetaData::createFromJsonObject(parameterValue.toObject(), emptyDefineMap, this);
        if (newMetaData->name().contains(m_indexedNameTag)) {
            m_indexedNameMetaDataList.append(RegexFactMetaDataPair_t(newMetaData->name(), newMetaData));
        } else {
            m_nameToMetaDataMap[newMetaData->name()] = newMetaData;
        }
    }
}


