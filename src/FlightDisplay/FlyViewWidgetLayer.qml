import QtQuick           2.12
import QtQuick.Controls  2.4
import QtQuick.Dialogs   1.3
import QtQuick.Layouts   1.12

import QtLocation     5.3
import QtPositioning  5.3
import QtQuick.Window 2.2
import QtQml.Models   2.1

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.FlightMap   1.0
import QUAVControl.ScreenTools 1.0

Item {
    id:         m_root

    property real   m_rightPanelWidth:       ScreenTools.defaultFontPixelWidth  * 50

    FlyViewInstrumentalPanel {
        id: instrumentPanel
        anchors.bottom:  parent.bottom
        anchors.right:   parent.right
        width:           m_rightPanelWidth
        visible:        !globals.videoOnWindow
    }

    MapScale {
        id:              mapScale
        anchors.margins: m_toolsMargin
        anchors.left:    parent.left
        anchors.top:     parent.top
        mapControl:      m_mapControl
        buttonsOnLeft:   true
        visible:         !ScreenTools.isTinyScreen &&
                         QUAVControl.corePlugin.options.flyView.showMapScale &&
                         !globals.videoOnWindow
    }
}
