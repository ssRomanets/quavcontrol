import QtQuick          2.3
import QtQuick.Controls 1.2
import QtLocation       5.3
import QtPositioning    5.3
import QtQuick.Dialogs  1.2

import QUAVControl               1.0

Map {
    id: m_map
    plugin:                     Plugin { name: "QGroundControl" }

    // https://bugreports.qt.io/browse/QTBUG-82185
    opacity:                    0.99

    property bool isSatelliteMap:               activeMapType.name.indexOf("Satellite")> -1 || activeMapType.name.indexOf("Hybrid") > -1
    property var  uavsPosition:                  QUAVControl.quavPositionManager.uavsPosition
    property bool allowUAVSLocationCenter:      false ///< true: map will center/zoom to gcs location one time
    property bool allowVehicleLocationCenter:   false ///< true: map will center/zoom to vehicle location one time
    property bool firstUAVSPositionReceived:    false ///< true: first gcs position update was responded to
    property bool firstVehiclePositionReceived: false ///< true: first vehicle position update was responded to

    property var m_activeVehicle:            QUAVControl.multiVehicleManager.activeVehicle
    property var m_activeVehicleCoordinate:  m_activeVehicle ? m_activeVehicle.coordinate : QtPositioning.coordinate()

    function setVisibleRegion(region) {
        // TODO: Is this still necessary with Qt 5.11?
        // This works around a bug on Qt where if you set a visibleRegion and then the user moves or zooms the map
        // and then you set the same visibleRegion the map will not move/scale appropriately since it thinks there
        // is nothing to do.
        m_map.visibleRegion = QtPositioning.rectangle(QtPositioning.coordinate(0, 0), QtPositioning.coordinate(0, 0))
        m_map.visibleRegion = region
    }

    function m_possiblyCenterToVehiclePosition() {
        if (!firstVehiclePositionReceived && allowVehicleLocationCenter && m_activeVehicleCoordinate.isValid)
        {
            firstVehiclePositionReceived = true
            center = m_activeVehicleCoordinate
            zoomLevel = QUAVControl.flightMapInitialZoom
        }
    }

    // Center map to gcs location
    onUavsPositionChanged : {
        console.log("onUavsPositionChanged")
        if (uavsPosition.isValid && allowUAVSLocationCenter && !firstUAVSPositionReceived && !firstVehiclePositionReceived) {
            firstUAVSPositionReceived = true
            //-- Only center on gsc if we have no vehicle (and we are supposed to do so)
            var m_activeVehicleCoordinate = m_activeVehicle ? m_activeVehicle.coordinate : QtPositioning.coordinate()
            if (
                QUAVControl.settingsManager.flyViewSettings.keepMapCenteredOnVehicle.rawValue ||
                !m_activeVehicleCoordinate.isValid
            )
            center = uavsPosition
        }
    }

    function updateActiveMapType() {
        var settings =  QUAVControl.settingsManager.flightMapSettings
        var fullMapName = settings.mapProvider.value + " " + settings.mapType.value

        for (var i = 0; i < m_map.supportedMapTypes.length; i++) {
            if (fullMapName === m_map.supportedMapTypes[i].name) {
                m_map.activeMapType = m_map.supportedMapTypes[i]
                return
            }
        }
    }

    onMapReadyChanged: {
        if (m_map.mapReady) {
            updateActiveMapType()
            m_possiblyCenterToVehiclePosition()
        }
    }

    Connections {
        target: QUAVControl.settingsManager.flightMapSettings.mapType
        function onRawValueChanged() { updateActiveMapType()}
    }

    Connections {
        target: QUAVControl.settingsManager.flightMapSettings.mapProvider
        function onRawValueChanged() { updateActiveMapType()}
    }

} // Map







