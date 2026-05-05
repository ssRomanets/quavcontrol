#pragma once

#include <QFile>

#include "comm/QUAVMAVLink.h"
#include "QUAVCachedFileDownload.h"
#include "StateMachine.h"
#include "ComponentInformationCache.h"

class Vehicle;
class ComponentInformationManager;
class CompInfo;

class RequestMetaDataTypeStateMachine : public StateMachine
{
    Q_OBJECT

public:
    RequestMetaDataTypeStateMachine(ComponentInformationManager* compMgr);

    void      request (CompInfo* compInfo);
    QString   typeToString(void);
    CompInfo* compInfo (void) { return m_compInfo;}

    //Overrides from StateMachine
    int            stateCount      (void) const final;
    const StateFn* rgStates        (void) const final;
    void           statesCompleted (void) const final;

private slots:
    void    m_httpDownloadComplete       (QString remoteFile, QString localFile, QString errorMsg);
    QString m_downloadCompleteJsonWorker (const QString& jsonFileName);

private:
    static void m_stateRequestCompInfo             (StateMachine* stateMachine);
    static void m_stateRequestCompInfoDeprecated   (StateMachine* stateMachine);
    static void m_stateRequestMetaDataJson         (StateMachine* stateMachine);
    static void m_stateRequestMetaDataJsonFallback (StateMachine* stateMachine);
    static void m_stateRequestTranslationJson      (StateMachine* stateMachine);
    static void m_stateRequestTranslate            (StateMachine* stateMachine);
    static void m_stateRequestComplete             (StateMachine* stateMachine);

    static bool m_urIsMAVLinkFTP                   (const QString& uri);
    void m_requestFile(const QString& cacheFileTag, bool crcValid, const QString& uri, QString& outputFileName);

    ComponentInformationManager* m_compMgr              = nullptr;
    CompInfo*                    m_compInfo             = nullptr;
    QString                      m_jsonMetadataFileName;
    QString                      m_jsonMetadataTranslatedFileName;
    bool                         m_jsonMetadataCrcValid = false;
    QString                      m_jsonTranslationFileName;

    QString*                     m_currentFileName = nullptr;
    QString                      m_currentCacheFileTag;
    bool                         m_currentFileValidCrc = false;

    static const StateFn m_rgStates[];
    static const int     m_cStates;
};


class ComponentInformationManager : public StateMachine
{
    Q_OBJECT

public:
    static constexpr int cachedFileMaxAgeSec = 3*24*3600;

    ComponentInformationManager(Vehicle* vehicle);

    typedef void (*RequestAllCompleteFn)(void* requestAllCompleteFnData);

    void     requestAllComponentInformation(RequestAllCompleteFn requestAllCompleteFn, void* requestAllCompleteFnData);
    Vehicle* vehicle (void) { return m_vehicle;}

    // Overrides from StateMachine
    int            stateCount (void) const final;
    const StateFn* rgStates   (void) const final;

    ComponentInformationCache& fileCache() {return m_fileCache;}

    void advance() override;

private:
    void m_stateRequestCompInfoComplete (void);
    bool m_isCompTypeSupported          (COMP_METADATA_TYPE type);
    void m_updateAllUri                 ();

    static QString m_getFileCacheTag(int compInfoType, uint32_t crc, bool isTranslation);

    static void m_stateRequestCompInfoGeneral         (StateMachine* stateMachine);
    static void m_stateRequestCompInfoGeneralComplete (StateMachine* stateMachine);
    static void m_stateRequestCompInfoParam           (StateMachine* stateMachine);
    static void m_stateRequestCompInfoEvents          (StateMachine* stateMachine);
    static void m_stateRequestCompInfoActuators       (StateMachine* stateMachine);
    static void m_stateRequestAllCompInfoComplete     (StateMachine* stateMachine);

    Vehicle*                        m_vehicle = nullptr;
    RequestMetaDataTypeStateMachine m_requestTypeStateMachine;
    RequestAllCompleteFn            m_requestAllCompleteFn     = nullptr;
    void*                           m_requestAllCompleteFnData = nullptr;
    QUAVCachedFileDownload*         m_cachedFileDownload;
    ComponentInformationCache&      m_fileCache;

    QMap<uint8_t, QMap<COMP_METADATA_TYPE, CompInfo*>> m_compInfoMap;

    static const StateFn m_rgStates[];
    static const int     m_cStates;

    friend class RequestMetaDataTypeStateMachine;
};









