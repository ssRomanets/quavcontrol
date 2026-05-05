
#include "FactSystem/FactSystem.h"
#include "ParameterManager.h"
#include "Vehicle/Vehicle.h"

ParameterManager::ParameterManager(Vehicle* vehicle)
                : QObject           (vehicle)
                , m_vehicle         (vehicle)
                , m_parametersReady (false)
{

}

bool ParameterManager::parameterExists(int componentId, const QString& paramName)
{
    bool ret = false;
    componentId = m_actualComponentId(componentId);
    if (m_mapCompId2FactMap.contains(componentId)) {
        ret = m_mapCompId2FactMap[componentId].contains(m_remapParamNameToVersion(paramName));
    }
    return ret;
}

Fact* ParameterManager::getParameter(int componentId, const QString& paramName)
{
    componentId = m_actualComponentId(componentId);
    QString mappedParamName = m_remapParamNameToVersion(paramName);
    if (!m_mapCompId2FactMap.contains(componentId) || ! m_mapCompId2FactMap[componentId].contains(mappedParamName)) {
        quavApp()->reportMissingParameter(componentId, mappedParamName);
        return &m_defaultFact;
    }
    return m_mapCompId2FactMap[componentId][mappedParamName];
}

/// Translates FactSystem::defaultComponentId to real component id if needed
int ParameterManager::m_actualComponentId(int componentId)
{
    if (componentId == FactSystem::defaultComponentId) {
        componentId = m_vehicle->defaultComponentId();
        if (componentId == FactSystem::defaultComponentId) {qWarning()<<m_logVehiclePrefix(-1)<<"Default component id not set";}
    }
    return componentId;
}

/// Remap a parameter from one firmware version to another
QString ParameterManager::m_remapParamNameToVersion(const QString& paramName)
{
    QString mappedParamName;

    if (!paramName.startsWith(QStringLiteral("r."))) {
        // No version mapping wanted
        return paramName;
    }

    int majorVersion = m_vehicle->firmwareMajorVersion();
    int minorVersion = m_vehicle->firmwareMinorVersion();

    mappedParamName = paramName.right(paramName.count() - 2);

    if (majorVersion == Vehicle::versionNotSetValue) {
        // Vehicle version unknown
        return mappedParamName;
    }

    const FirmwarePlugin::remapParamNameMajorVersionMap_t& majorVersionRemap =
            m_vehicle->firmwarePlugin()->paramNameRemapMajorVersionMap();

    if (!majorVersionRemap.contains(majorVersion)) {
        return mappedParamName;
    }

    const FirmwarePlugin::remapParamNameMinorVersionRemapMap_t& remapMinorVersion = majorVersionRemap[majorVersion];

    for (
         int currentMinorVersion = m_vehicle->firmwarePlugin()->remapParamNameHigestMinorVersionNumber(majorVersion);
         currentMinorVersion > minorVersion;
         currentMinorVersion--
    ) {
        if (remapMinorVersion.contains(currentMinorVersion)) {
            const FirmwarePlugin::remapParamNameMap_t& remap = remapMinorVersion[currentMinorVersion];

            if (remap.contains(mappedParamName)) {
                QString toParamName = remap[mappedParamName];
                mappedParamName = toParamName;
            }
        }
    }

    return mappedParamName;
}

QString ParameterManager::m_logVehiclePrefix(int componentId)
{
    if (componentId == -1) {
        return QString("V:%1").arg(m_vehicle->id());
    } else {
        return QString("V:%1 C:%2").arg(m_vehicle->id()).arg(componentId);
    }
}

bool ParameterManager::pendingWrites(void)
{
    for (int compId: m_waitingWriteParamNameMap.keys()) {
        if (m_waitingWriteParamNameMap[compId].count()) { return true;}
    }
    return false;
}

