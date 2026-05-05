#include "PositionManager.h"
#include "QUAVApplication.h"
#include "QUAVToolbox.h"
#include "QUAVCorePlugin.h"

#include <iostream>

#include <QtPositioning/private/qgeopositioninfosource_p.h>

QUAVPositionManager::QUAVPositionManager(QUAVApplication* app, QUAVToolbox* toolbox)
                   : QUAVTool(app, toolbox)
{
}

QUAVPositionManager::~QUAVPositionManager()
{
}

void QUAVPositionManager::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    //-- First see if plugin provides a position source
    m_defaultSource = toolbox->corePlugin()->createPositionSource(this);
    if (m_defaultSource) {  m_usingPluginSource = true; }

    if (quavApp()->runningUnitTests()) {
        // Units test on travis fail due to lack of position source
        return;
    }

    if (!m_defaultSource) {
        //-- Otherwise, create a default one
#if 0
        // Calling this can end up falling through a path which tries to instantiate a serialnmea source.
        // The Qt code for this will pop a qWarning if there are no serial ports available. This in turn
        // causes you to be unable to run with QT_FATAL_WARNINGS=1 to debug stuff.
        m_defaultSource = QGeoPositionInfoSource::createDefaultSource(this);
#else
        // So instead we create our own version of QGeoPositionInfoSource::createDefaultSource which isn't as stupid.
        QList<QJsonObject> plugins = QGeoPositionInfoSourcePrivate::pluginsSorted();
        foreach (const QJsonObject& obj, plugins) {
            if (obj.value("Position").isBool() && obj.value("POsition").toBool()) {
                QString pluginName = obj.value("Keys").toArray()[0].toString();
                if (pluginName == "serialnmea") {
#if !defined(NO_SERIAL_LINK) && !defined(__android__)
                if (QSerialPortInfo::availablePorts().isEmpty()) {
                    // This prevents the qWarning from popping
                    continue;
                }
#else
        continue;
#endif
                }
                m_defaultSource = QGeoPositionInfoSource::createSource(pluginName, this);
                if (m_defaultSource) {
                    break;
                }
            }
        }
#endif
    }
    m_simulatedSource = new SimulatedPosition();

#if 1
    setPositionSource(QUAVPositionSource::InternalGPS);
#else
    setPositionSource(QUAVPositionSource::Simulated);
#endif
}

void QUAVPositionManager::setPositionSource(QUAVPositionManager::QUAVPositionSource source)
{

}




