#pragma once

#include "CompInfo.h"

#include <QMap>
#include <QObject>

class Vehicle;

class CompInfoGeneral : public CompInfo
{
    Q_OBJECT

public:
    CompInfoGeneral(uint8_t compId, Vehicle* vehicle, QObject* parent = nullptr);

    bool isMetaDataTypeSupported(COMP_METADATA_TYPE type) { return m_supportedTypes.contains(type);}

    void setUris(CompInfo& compInfo) const;

    // Overrides from CompInfo
    void setJson(const QString& metadataJsonFileName) override;

private:
    QMap<COMP_METADATA_TYPE, Uris>  m_supportedTypes;
    static const char*              m_jsonMetadataTypesKey;
};

