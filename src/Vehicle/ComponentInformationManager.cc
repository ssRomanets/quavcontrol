#include "Vehicle.h"
#include "ComponentInformationManager.h"
#include "CompInfoGeneral.h"
#include "CompInfoParam.h"
#include "CompInfoEvents.h"
#include "CompInfoActuators.h"
#include "Compression/QUAVLZMA.h"
#include "QUAVApplication.h"

const ComponentInformationManager::StateFn ComponentInformationManager::m_rgStates[] = {
    ComponentInformationManager::m_stateRequestCompInfoGeneral        ,
    ComponentInformationManager::m_stateRequestCompInfoGeneralComplete,
    ComponentInformationManager::m_stateRequestCompInfoParam          ,
    ComponentInformationManager::m_stateRequestCompInfoEvents         ,
    ComponentInformationManager::m_stateRequestCompInfoActuators      ,
    ComponentInformationManager::m_stateRequestAllCompInfoComplete
};

const int ComponentInformationManager::m_cStates =
        sizeof(ComponentInformationManager::m_rgStates)/sizeof(ComponentInformationManager::m_rgStates[0]);

const RequestMetaDataTypeStateMachine::StateFn RequestMetaDataTypeStateMachine::m_rgStates[] = {
    RequestMetaDataTypeStateMachine::m_stateRequestCompInfo,
    RequestMetaDataTypeStateMachine::m_stateRequestCompInfoDeprecated   ,
    RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJson         ,
    RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJsonFallback ,
    RequestMetaDataTypeStateMachine::m_stateRequestTranslationJson      ,
    RequestMetaDataTypeStateMachine::m_stateRequestTranslate            ,
    RequestMetaDataTypeStateMachine::m_stateRequestComplete
};

const int RequestMetaDataTypeStateMachine::m_cStates =
        sizeof(RequestMetaDataTypeStateMachine::m_rgStates)/sizeof(RequestMetaDataTypeStateMachine::m_rgStates[0]);


static void m_requestMessageResultHandler(
    void* resultHandlerData, MAV_RESULT result,
    Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
)
{
    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(resultHandlerData);

    if (result == MAV_RESULT_ACCEPTED) {
        mavlink_component_metadata_t componentMetadata;
        mavlink_msg_component_metadata_decode(&message, &componentMetadata);
        requestMachine->compInfo()->setUriMetaData(componentMetadata.uri, componentMetadata.file_crc);
    }

    requestMachine->advance();
}

static void m_requestMessageResultHandlerDeprecated(
    void* resultHandlerData, MAV_RESULT result,
    Vehicle::RequestMessageResultHandlerFailureCode_t failureCode, const mavlink_message_t& message
) {
    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(resultHandlerData);

    if (result == MAV_RESULT_ACCEPTED) {
        mavlink_component_information_t componentInformation;
        mavlink_msg_component_information_decode(&message, &componentInformation);
        requestMachine->compInfo()->setUriMetaData(
            componentInformation.general_metadata_uri,
            componentInformation.general_metadata_file_crc
        );
    } else {
        switch (failureCode) {
            case Vehicle::RequestMessageFailureCommandError:
            {
//                qDebug() << QStringLiteral("MAV_CMD_REQUEST_MESSAGE COMPONENT_INFORMATION %1 error(%2)")
//                            .arg(requestMachine->typeToString()).arg(QUAVMAVLink::mavResultToString(result));
                break;
            }
            case Vehicle::RequestMessageFailureCommandNotAcked:
            {
//                qDebug() << QStringLiteral("MAV_CMD_REQUEST_MESSAGE COMPONENT_INFORMATION %1 no response to command from vehicle").arg(requestMachine->typeToString());
                break;
            }
            case Vehicle::RequestMessageFailureMessageNotReceived:
            {
//                qDebug() << QStringLiteral("MAV_CMD_REQUEST_MESSAGE COMPONENT_INFORMATION %1 vehicle did not send requested message").arg(requestMachine->typeToString());
                break;
            }
            default: break;
        }
    }
    requestMachine->advance();
}

ComponentInformationManager::ComponentInformationManager(Vehicle* vehicle)
                           : m_vehicle(vehicle)
                           , m_requestTypeStateMachine(this)
                           , m_cachedFileDownload(
                                new QUAVCachedFileDownload(
                                     this,
                                     QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QLatin1String("/QGCCompInfoFileDownloadCache")
                                )
                             )
                           , m_fileCache(ComponentInformationCache::defaultInstance())
{
    m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_GENERAL]   = new CompInfoGeneral  (MAV_COMP_ID_AUTOPILOT1, vehicle, this);
    m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_PARAMETER] = new CompInfoParam    (MAV_COMP_ID_AUTOPILOT1, vehicle, this);
    m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_EVENTS]    = new CompInfoEvents   (MAV_COMP_ID_AUTOPILOT1, vehicle, this);
    m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_ACTUATORS] = new CompInfoActuators(MAV_COMP_ID_AUTOPILOT1, vehicle, this);
}

int ComponentInformationManager::stateCount(void) const
{
    return m_cStates;
}

const ComponentInformationManager::StateFn* ComponentInformationManager::rgStates(void) const
{
    return &m_rgStates[0];
}

void ComponentInformationManager::advance()
{
    StateMachine::advance();
}

void ComponentInformationManager::requestAllComponentInformation (
    RequestAllCompleteFn requestAllCompleteFn, void* requestAllCompleteFnData
) {
//    qDebug()<<"ComponentInformationManager::requestAllComponentInformation";

    m_requestAllCompleteFn     = requestAllCompleteFn;
    m_requestAllCompleteFnData = requestAllCompleteFnData;
    start();
}

void ComponentInformationManager::m_stateRequestCompInfoGeneral         (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoGeneral";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);
    compMgr->m_requestTypeStateMachine.request(compMgr->m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_GENERAL]);
}


void ComponentInformationManager::m_stateRequestCompInfoGeneralComplete (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoGeneralComplete";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);
    compMgr->m_updateAllUri();
    compMgr->advance();
}

void ComponentInformationManager::m_stateRequestCompInfoParam           (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoParam";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);

    if (compMgr->m_isCompTypeSupported(COMP_METADATA_TYPE_PARAMETER)) {
        compMgr->m_requestTypeStateMachine.request(compMgr->m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_PARAMETER]);
    } else {
//        qDebug() << "m_stateRequestCompInfoParam skipping, not supported";
        compMgr->advance();
    }
}

void ComponentInformationManager::m_stateRequestCompInfoEvents          (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoEvents";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);
    if (compMgr->m_isCompTypeSupported(COMP_METADATA_TYPE_EVENTS)) {
        compMgr->m_requestTypeStateMachine.request(compMgr->m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_EVENTS]);
    } else {
//        qDebug() << "m_stateRequestCompInfoEvents skipping, not supported";
        compMgr->advance();
    }
}

void ComponentInformationManager::m_stateRequestCompInfoActuators       (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoActuators";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);
    if (compMgr->m_isCompTypeSupported(COMP_METADATA_TYPE_ACTUATORS)) {
        compMgr->m_requestTypeStateMachine.request(compMgr->m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_ACTUATORS]);
    } else {
//        qDebug() << "m_stateRequestCompInfoEvents skipping, not supported";
        compMgr->advance();
    }
}

void ComponentInformationManager::m_stateRequestAllCompInfoComplete     (StateMachine* stateMachine)
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestAllCompInfoComplete";

    ComponentInformationManager* compMgr = static_cast<ComponentInformationManager*>(stateMachine);
    (*compMgr->m_requestAllCompleteFn)(compMgr->m_requestAllCompleteFnData);
    compMgr->m_requestAllCompleteFn = nullptr;
    compMgr->m_requestAllCompleteFnData = nullptr;
}

bool ComponentInformationManager::m_isCompTypeSupported (COMP_METADATA_TYPE type)
{
    return qobject_cast<CompInfoGeneral*>(m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_GENERAL])->isMetaDataTypeSupported(type);
}

void ComponentInformationManager::m_updateAllUri ()
{
//    qDebug()<<"ComponentInformationManager::m_updateAllUri";
    CompInfoGeneral* general = qobject_cast<CompInfoGeneral*>(m_compInfoMap[MAV_COMP_ID_AUTOPILOT1][COMP_METADATA_TYPE_GENERAL]);
    for (auto& compInfo : m_compInfoMap[MAV_COMP_ID_AUTOPILOT1]) {  general->setUris(*compInfo); }
}

void ComponentInformationManager::m_stateRequestCompInfoComplete()
{
//    qDebug()<<"ComponentInformationManager::m_stateRequestCompInfoComplete";
    advance();
}

QString ComponentInformationManager::m_getFileCacheTag(int compInfoType, uint32_t crc, bool isTranslation)
{
    return QString::asprintf("%08x_%02i_%i", crc, compInfoType, (int)isTranslation);
}

RequestMetaDataTypeStateMachine::RequestMetaDataTypeStateMachine(ComponentInformationManager* compMgr)
                                : m_compMgr(compMgr)
{
}

void RequestMetaDataTypeStateMachine::request(CompInfo* compInfo)
{
    m_compInfo   = compInfo;
    m_stateIndex = -1;
    m_jsonMetadataFileName.clear();
    m_jsonMetadataFileName.clear();

    start();
}

int RequestMetaDataTypeStateMachine::stateCount() const
{
    return m_cStates;
}

const RequestMetaDataTypeStateMachine::StateFn* RequestMetaDataTypeStateMachine::rgStates() const
{
    return &m_rgStates[0];
}

void RequestMetaDataTypeStateMachine::statesCompleted() const
{
    m_compMgr->m_stateRequestCompInfoComplete();
}

void RequestMetaDataTypeStateMachine::m_httpDownloadComplete (QString remoteFile, QString localFile, QString errorMsg)
{
//    qDebug() << "RequestMetaDataTypeStateMachine::_httpDownloadComplete remoteFile:localFile:errorMsg" << remoteFile << localFile << errorMsg;

    disconnect(
        qobject_cast<QUAVCachedFileDownload*>(sender()), &QUAVCachedFileDownload::downloadComplete,
        this, &RequestMetaDataTypeStateMachine::m_httpDownloadComplete
    );

    if (errorMsg.isEmpty()) {
        if (m_currentFileName) {*m_currentFileName = m_downloadCompleteJsonWorker(localFile);}
    } else if (quavApp()->runningUnitTests()) {
        // Unit test should always succeed
//        qWarning() << "RequestMetaDataTypeStateMachine::_httpDownloadCompleteMetaDataJson failed remoteFile:localFile:errorMsg"
//                   << remoteFile << localFile << errorMsg;
    }

    advance();
}

QString RequestMetaDataTypeStateMachine::m_downloadCompleteJsonWorker (const QString& fileName)
{
    QString outputFileName = fileName;

    if (fileName.endsWith(".lzma", Qt::CaseInsensitive) || fileName.endsWith(".xz", Qt::CaseInsensitive)) {
        outputFileName =
                (QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).absoluteFilePath(m_currentCacheFileTag));
        if (QUAVLZMA::inflateLZMAFile(fileName, outputFileName)) {
            QFile(fileName).remove();
        } else {
//            qWarning() << "Inflate of compressed json failed" << m_currentCacheFileTag;
            outputFileName.clear();
        }
    } else {
        outputFileName = fileName;
    }

    if (m_currentFileValidCrc) {
        // cache the file (this will move/remove the temp file as well)
        outputFileName = m_compMgr->fileCache().insert(m_currentCacheFileTag, outputFileName);
    }
    return outputFileName;
}

QString RequestMetaDataTypeStateMachine::typeToString(void)
{
    switch (m_compInfo->type) {
        case COMP_METADATA_TYPE_GENERAL:     return "COMP_METADATA_TYPE_GENERAL";
        case COMP_METADATA_TYPE_PARAMETER:   return "COMP_METADATA_TYPE_PARAMETER";
        case COMP_METADATA_TYPE_COMMANDS:    return "COMP_METADATA_TYPE_COMMANDS";
        case COMP_METADATA_TYPE_PERIPHERALS: return "COMP_METADATA_TYPE_PERIPHERALS";
        case COMP_METADATA_TYPE_EVENTS:      return "COMP_METADATA_TYPE_EVENTS";
        case COMP_METADATA_TYPE_ACTUATORS:   return "COMP_METADATA_TYPE_ACTUATORS";
        default: break;
    }
    return "Unknown";
}

void RequestMetaDataTypeStateMachine::m_stateRequestCompInfo(StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestCompInfo";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    Vehicle*                         vehicle        = requestMachine->m_compMgr->vehicle();
    WeakLinkInterfacePtr             weakLink       = vehicle->vehicleLinkManager()->primaryLink();

    if (requestMachine->m_compInfo->type != COMP_METADATA_TYPE_GENERAL) {
        requestMachine->advance();
        return;
    }

    if (weakLink.expired()) {
//        qDebug()
//                << QStringLiteral("m_stateRequestCompInfo Skipping component information %1 request due to no primary link")
//                   .arg(requestMachine->typeToString());
        stateMachine->advance();
    } else {
        SharedLinkInterfacePtr sharedLink = weakLink.lock();
        if (sharedLink->linkConfiguration()->isHighLatency() || sharedLink->isPX4Flow() || sharedLink->isLogReplay()) {
//            qDebug() << QStringLiteral("m_stateRequestCompInfo Skipping component information %1 request due to link type").arg(requestMachine->typeToString());
            stateMachine->advance();
        } else {
//            qDebug() << "Requesting component metadata" << requestMachine->typeToString();
            vehicle->requestMessage(
                m_requestMessageResultHandler,
                stateMachine,
                MAV_COMP_ID_AUTOPILOT1,
                MAVLINK_MSG_ID_COMPONENT_METADATA
            );
        }
    }
}

void RequestMetaDataTypeStateMachine::m_stateRequestCompInfoDeprecated(StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestCompInfoDeprecated";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    Vehicle*                         vehicle        = requestMachine->m_compMgr->vehicle();
    WeakLinkInterfacePtr             weakLink       = vehicle->vehicleLinkManager()->primaryLink();

    if (requestMachine->m_compInfo->type != COMP_METADATA_TYPE_GENERAL) {
        requestMachine->advance();
        return;
    }

    if (requestMachine->m_compInfo->crcMetaDataValid()) {
//        qDebug() << "COMPONENT_METADATA available, skipping COMPONENT_INFORMATION";
        requestMachine->advance();
        return;
    }

    if (weakLink.expired()) {
//        qDebug() << QStringLiteral("_stateRequestCompInfo Skipping component information %1 request due to no primary link").arg(requestMachine->typeToString());
        stateMachine->advance();
    } else {
        SharedLinkInterfacePtr sharedLink = weakLink.lock();
        if (sharedLink->linkConfiguration()->isHighLatency() || sharedLink->isPX4Flow() || sharedLink->isLogReplay()) {
//            qDebug() << QStringLiteral("m_stateRequestCompInfo Skipping component information %1 request due to link type").arg(requestMachine->typeToString());
            stateMachine->advance();
        } else {
//            qDebug() << "Requesting component information" << requestMachine->typeToString();
            vehicle->requestMessage(
                m_requestMessageResultHandlerDeprecated, stateMachine,
                MAV_COMP_ID_AUTOPILOT1, MAVLINK_MSG_ID_COMPONENT_INFORMATION
            );
        }
    }
}

void RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJson      (StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJson";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    CompInfo*                        compInfo       = requestMachine->compInfo();
    const QString fileTag = ComponentInformationManager::m_getFileCacheTag(compInfo->type, compInfo->crcMetaData(), false);
    const QString uri                      = compInfo->uriMetaData();
    requestMachine->m_jsonMetadataCrcValid = compInfo->crcMetaDataValid();

    requestMachine->m_requestFile(fileTag, compInfo->crcMetaDataValid(), uri, requestMachine->m_jsonMetadataFileName);
}

void RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJsonFallback (StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJsonFallback";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    if (!requestMachine->m_jsonMetadataFileName.isEmpty()) {
        requestMachine->advance();
        return;
    }
//    qDebug() << "RequestMetaDataTypeStateMachine::m_stateRequestMetaDataJsonFallback: trying fallback download";

    CompInfo*     compInfo    = requestMachine->compInfo();
    const QString fileTag =
            ComponentInformationManager::m_getFileCacheTag(compInfo->type, compInfo->crcMetaDataFallback(), false);
    const QString uri                      = compInfo->uriMetaDataFallback();
    requestMachine->m_jsonMetadataCrcValid = compInfo->crcMetaDataFallbackValid();
    requestMachine->m_requestFile(fileTag, compInfo->crcMetaDataFallbackValid(), uri, requestMachine->m_jsonMetadataFileName);
}

void RequestMetaDataTypeStateMachine::m_stateRequestTranslationJson      (StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestTranslationJson";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    CompInfo*                        compInfo       = requestMachine->compInfo();
    const QString                    uri            = compInfo->uriTranslation();
    requestMachine->m_requestFile("", false, uri, requestMachine->m_jsonTranslationFileName);
}

void RequestMetaDataTypeStateMachine::m_stateRequestTranslate            (StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestTranslate";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    requestMachine->m_jsonMetadataTranslatedFileName = "";
    if (requestMachine->m_jsonTranslationFileName.isEmpty()) {
//        qDebug()<<"requestMachine->m_jsonTranslationFileName.isEmpty()";
        requestMachine->advance();
    } else {

    }
}

void RequestMetaDataTypeStateMachine::m_stateRequestComplete (StateMachine* stateMachine)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_stateRequestComplete";

    RequestMetaDataTypeStateMachine* requestMachine = static_cast<RequestMetaDataTypeStateMachine*>(stateMachine);
    CompInfo*                        compInfo       = requestMachine->compInfo();

    if (requestMachine->m_jsonMetadataTranslatedFileName.isEmpty()) {
        compInfo->setJson(requestMachine->m_jsonMetadataFileName);
    } else {
        compInfo->setJson(requestMachine->m_jsonMetadataTranslatedFileName);
        QFile(requestMachine->m_jsonMetadataTranslatedFileName).remove();
    }

    // if we don't have a CRC we didn't cache the file and we need to delete it
    if (!requestMachine->m_jsonMetadataCrcValid && !requestMachine->m_jsonMetadataFileName.isEmpty()) {
        QFile(requestMachine->m_jsonMetadataFileName).remove();
    }
    if (!requestMachine->m_jsonMetadataCrcValid && !requestMachine->m_jsonMetadataFileName.isEmpty()) {
        QFile(requestMachine->m_jsonTranslationFileName).remove();
    }

    requestMachine->advance();
}

bool RequestMetaDataTypeStateMachine::m_urIsMAVLinkFTP  (const QString& uri)
{
    return uri.startsWith(QStringLiteral("%1://").arg(FTPManager::mavlinkFTPScheme), Qt::CaseInsensitive);
}

void RequestMetaDataTypeStateMachine::m_requestFile(
    const QString& cacheFileTag, bool crcValid, const QString& uri, QString& outputFileName
)
{
//    qDebug()<<"RequestMetaDataTypeStateMachine::m_requestFile";
//    FTPManager* ftpManager = m_compInfo->vehicle->ftpManager();

    m_currentCacheFileTag  = cacheFileTag;
    m_currentFileName      = &outputFileName;
    m_currentFileValidCrc  = crcValid;
    outputFileName.clear();

    if (m_compInfo->available() && !uri.isEmpty()) {
//        qDebug() << "cacheFileTag " << cacheFileTag;
        const QString cachedFile = crcValid ? m_compMgr->fileCache().access(cacheFileTag) : "";
//        qDebug() << "cachedFile " << cachedFile;

        if (cachedFile.isEmpty()) {

//            qDebug() << "Downloading json" << uri;
            if (m_urIsMAVLinkFTP(uri)) {
//                qDebug()<<"m_uriIsMAVLinkFTP(uri)";
            } else {
//                qDebug()<<"!m_uriIsMAVLinkFTP(uri)";
                connect(
                    m_compMgr->m_cachedFileDownload, &QUAVCachedFileDownload::downloadComplete,
                    this, &RequestMetaDataTypeStateMachine::m_httpDownloadComplete
                );
                if (m_compMgr->m_cachedFileDownload->download(uri, crcValid ? 0 : ComponentInformationManager::cachedFileMaxAgeSec)) {
                    qDebug()<<"downloadStartTime.start";
                } else {
                    qWarning() << "RequestMetaDataTypeStateMachine::m_requestFile QGCCachedFileDownload::download returned failure";
                    disconnect(
                        m_compMgr->m_cachedFileDownload, &QUAVCachedFileDownload::downloadComplete,
                        this, &RequestMetaDataTypeStateMachine::m_httpDownloadComplete
                    );
                    advance();
                }
            }

        } else {
//            qDebug() << "Using cached file" << cachedFile;
            outputFileName = cachedFile;
            advance();
        }

    } else {
//        qDebug() << "Skipping download. Component information not available for" << m_currentCacheFileTag;
        advance();
    }
}












