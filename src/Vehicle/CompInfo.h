#pragma once

#include "comm/QUAVMAVLink.h"

#include <QObject>

class Vehicle;
class CompInfoGeneral;

/// Base class for all CompInfo types
class CompInfo: public QObject
{
    Q_OBJECT

public:
    CompInfo(COMP_METADATA_TYPE type, uint8_t compId, Vehicle* vehicle, QObject* parent = nullptr);

    const QString& uriMetaData()     const {return m_uris.uriMetaData; }
    const QString& uriMetaDataFallback() const {return m_uris.uriMetaDataFallback; }
    const QString& uriTranslation()  const {return m_uris.uriTranslation; }

    uint32_t crcMetaData()          const { return m_uris.crcMetaData;              }
    uint32_t crcMetaDataFallback()  const { return m_uris.crcMetaDataFallback;      }
    bool crcMetaDataValid()         const { return m_uris.crcMetaDataValid;         }
    bool crcMetaDataFallbackValid() const { return m_uris.crcMetaDataFallbackValid; }

    void setUriMetaData(const QString& uri, uint32_t crc);

    virtual void setJson(const QString& metaDataJsonFileName) = 0;

    bool available() const { return !m_uris.uriMetaData.isEmpty();}

    const COMP_METADATA_TYPE type;
    Vehicle* const           vehicle = nullptr;
    const uint8_t            compId = MAV_COMP_ID_ALL;

private:
    friend class CompInfoGeneral;

    struct Uris {
        bool crcMetaDataValid         = false;
        bool crcMetaDataFallbackValid = false;

        uint32_t crcMetaData         = 0;
        uint32_t crcMetaDataFallback = 0;

        QString uriMetaData = 0;
        QString uriMetaDataFallback = 0;
        QString uriTranslation;
        QString uriTranslationFallback;
    };
    Uris m_uris;
};


