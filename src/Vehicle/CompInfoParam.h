#pragma once

#include "CompInfo.h"
#include "FactSystem/FactMetaData.h"

#include <QObject>

class FactMetaData;
class Vehicle;

class CompInfoParam : public CompInfo
{
    Q_OBJECT

public:
    CompInfoParam(uint8_t compId, Vehicle* vehicle, QObject* parent = nullptr);

    // Overrides from CompInfo
    void setJson(const QString& metadataJsonFileName) override;

private:

    typedef QPair<QString, FactMetaData*> RegexFactMetaDataPair_t;

    bool                              m_noJsonMetadata = true;
    FactMetaData::NameToMetaDataMap_t m_nameToMetaDataMap;
    QList<RegexFactMetaDataPair_t>    m_indexedNameMetaDataList;

    static const char* m_jsonParametersKey;
    static const char* m_indexedNameTag;
};










