#include "QUAVControlQmlGlobal.h"
#include <iostream>

const char* QUAVControlQmlGlobal::m_flightMapPositionSettingsGroup        = "FlightMapPosition";
const char* QUAVControlQmlGlobal::m_flightMapPositionLatitudeSettingsKey  = "Latitude";
const char* QUAVControlQmlGlobal::m_flightMapPositionLongitudeSettingsKey = "Longitude";
const char* QUAVControlQmlGlobal::m_flightMapZoomSettingsKey              = "FlightMapZoom";

QGeoCoordinate QUAVControlQmlGlobal::m_coord = QGeoCoordinate(0.0, 0.0);
double         QUAVControlQmlGlobal::m_zoom  = 2;

QUAVControlQmlGlobal::QUAVControlQmlGlobal(QUAVApplication* app, QUAVToolbox* toolbox)
                    : QUAVTool(app, toolbox)
{
    // We clear the parent on this object since we run into shutdown problems caused by hybrid qml app. Instead we let it leak on shutdown.
    setParent(nullptr);

    // Load last coordinates and zoom from config file
    QSettings settings("FlightMapPosition.ini", QSettings::IniFormat);
    settings.beginGroup(m_flightMapPositionSettingsGroup);

    m_coord.setLatitude(settings.value(m_flightMapPositionLatitudeSettingsKey).toDouble());
    m_coord.setLongitude(settings.value(m_flightMapPositionLongitudeSettingsKey).toDouble());
    m_zoom = settings.value(m_flightMapZoomSettingsKey).toDouble();

    m_flightMapPositionSettledTimer.setSingleShot(true);
    m_flightMapPositionSettledTimer.setInterval(1000);

    connect(&m_flightMapPositionSettledTimer, &QTimer::timeout, [](){
        // When they settle, save flightMapPosition and Zoom to the config file
        QSettings settings("FlightMapPosition.ini", QSettings::IniFormat);
        settings.beginGroup(m_flightMapPositionSettingsGroup);
        settings.setValue(m_flightMapPositionLatitudeSettingsKey, m_coord.latitude());
        settings.setValue(m_flightMapPositionLongitudeSettingsKey, m_coord.longitude());
        settings.setValue(m_flightMapZoomSettingsKey, m_zoom);
    });    

    connect(this, &QUAVControlQmlGlobal::flightMapPositionChanged, this, [this](QGeoCoordinate){
        if (!m_flightMapPositionSettledTimer.isActive()) { m_flightMapPositionSettledTimer.start(); }
    });

    connect(this, &QUAVControlQmlGlobal::flightMapZoomChanged, this, [this](double){
        if (!m_flightMapPositionSettledTimer.isActive()) { m_flightMapPositionSettledTimer.start(); }
    });
}

QUAVControlQmlGlobal::~QUAVControlQmlGlobal() {}

void QUAVControlQmlGlobal::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);

    m_multiVehicleManager = toolbox->multiVehicleManager();
    m_quavPositionManager = toolbox->quavPositionManager();
    m_videoManager        = toolbox->videoManager();
    m_settingsManager     = toolbox->settingsManager();
    m_corePlugin          = toolbox->corePlugin();
    m_globalPalette       = new QUAVPalette(this);
}

void QUAVControlQmlGlobal::setFlightMapPosition(QGeoCoordinate& coordinate)
{
    if (coordinate != flightMapPosition()) {
        m_coord.setLatitude(coordinate.latitude());
        m_coord.setLongitude(coordinate.longitude());
        emit flightMapPositionChanged(coordinate);
    }
}

void QUAVControlQmlGlobal::setFlightMapZoom(double zoom)
{
    if (zoom != flightMapZoom()) {
        m_zoom = zoom;
        emit flightMapZoomChanged(zoom);
    }
}
