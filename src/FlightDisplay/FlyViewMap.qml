import QtQuick                      2.11
import QtQuick.Controls             2.4
import QtLocation                   5.3
import QtPositioning                5.3
import QtQuick.Dialogs              1.2
import QtQuick.Layouts              1.11

import QUAVControl               1.0

import QUAVControl.Controls      1.0
import QUAVControl.FlightDisplay 1.0
import QUAVControl.FlightMap     1.0
import QUAVControl.ScreenTools   1.0

FlightMap {
    id:                         m_root
    allowUAVSLocationCenter:     true
    allowVehicleLocationCenter: !m_keepVehicleCentered
    zoomLevel:                  QUAVControl.flightMapZoom
    center:                     QUAVControl.flightMapPosition

    property bool pipMode:       false // true: map is shown in a small pip mode
    property bool m_keepVehicleCentered: pipMode ? true : false
    property bool m_saveZoomLevelSetting: true

    onZoomLevelChanged: { if (m_saveZoomLevelSetting) { QUAVControl.flightMapZoom = zoomLevel } }
    onCenterChanged:    {                               QUAVControl.flightMapPosition = center  }
}
