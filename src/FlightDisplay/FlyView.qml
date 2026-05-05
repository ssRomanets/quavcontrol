import QtQuick                  2.12
import QtQuick.Controls         2.4
import QtQuick.Dialogs          1.3
import QtQuick.Layouts          1.12

import QtLocation               5.3
import QtPositioning            5.3
import QtQuick.Window           2.2
import QtQml.Models             2.1

import QUAVControl               1.0
import QUAVControl.Controls      1.0
import QUAVControl.FlightMap     1.0
import QUAVControl.ScreenTools   1.0

Item {
    id: m_root

    property real   m_toolsMargin:           ScreenTools.defaultFontPixelWidth * 0.75
    property real   m_rightPanelWidth:       ScreenTools.defaultFontPixelWidth  * 45

    property var    m_mapControl:            mapControl
    property real   m_fullItemZorder:        0

    FlyViewWidgetLayer {
        id:                widgetLayer
        anchors.top:       parent.top
        anchors.bottom:    parent.bottom
        anchors.left:      parent.left
        anchors.right:     parent.right
        z:                 m_fullItemZorder + 1
        visible:           !QUAVControl.videoManager.fullScreen
    }

    FlyViewMap {
        id:           mapControl
        anchors.fill: parent
        visible:      !globals.videoAct
    }

    FlyViewVideo {
        id:           videoControl
        anchors.fill: parent
        visible:      true
    }
}
