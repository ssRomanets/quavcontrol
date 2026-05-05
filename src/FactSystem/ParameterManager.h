#pragma once

#include "Fact.h"

#include <QMap>
#include "QObject"

class Vehicle;

class ParameterManager : public QObject
{
    Q_OBJECT

public:
    ParameterManager(Vehicle* vehicle);

    Q_PROPERTY(bool parametersReady READ parametersReady NOTIFY parametersReadyChanged)
    Q_PROPERTY(bool pendingWrites   READ pendingWrites   NOTIFY pendingWritesChanged)

    bool parametersReady (void) const {return m_parametersReady;}

    /// Returns true if the specifed parameter exists
    ///     @param componentId: Component id or FactSystem::defaultComponentId
    ///     @param name: Parameter name
    bool parameterExists(int componentId, const QString& paramName);

    /// Returns the specified Parameter. Returns a default empty fact is parameter does not exists. Also will pop
    /// a missing parameter error to user if parameter does not exist.
    ///     @param componentId: Component id or FactSystem::defaultComponentId
    ///     @param name: Parameter name
    Fact* getParameter(int componentId, const QString& paramName);

    bool pendingWrites(void);

signals:
    void parametersReadyChanged (bool parametersReady);
    void pendingWritesChanged   (bool pendingWrites  );

private:
    int     m_actualComponentId       (int componentId);
    QString m_remapParamNameToVersion (const QString& paramName);
    QString m_logVehiclePrefix        (int componentId);

    Vehicle* m_vehicle;

    bool m_parametersReady;

    QMap<int, QMap<QString, Fact*>> m_mapCompId2FactMap;

    QMap<int, QMap<QString, int>>   m_waitingWriteParamNameMap;

    Fact m_defaultFact;
};
