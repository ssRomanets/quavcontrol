import QtQuick         2.12
import QtQuick.Layouts 1.12

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0
import QUAVControl.FlightMap   1.0
import QUAVControl.Palette     1.0

ColumnLayout {
    id: root
    spacing: ScreenTools.defaultFontPixelHeight/4

    property real m_innerRadius: (width - (m_topBottomMargin*3))/4
    property real m_outerRadius: m_innerRadius + m_topBottomMargin
    property real m_spacing:     ScreenTools.defaultFontPixelHeight*0.33
    property real m_topBottomMargin: (width*0.05)/2

    QUAVPalette {id: quavPal}

    Rectangle {
        id:               visualInstrument
        height:           m_outerRadius*2
        Layout.fillWidth: true
        color:            "transparent"

        QUAVAttitudeWidget {
            id: attitude
            anchors.leftMargin: m_topBottomMargin
            anchors.left: parent.left
            size: m_innerRadius*2
            vehicle: globals.activeVehicle
            anchors.verticalCenter: parent.verticalCenter
        }

        QUAVCompassWidget {
            id: compass
            anchors.leftMargin: m_spacing
            anchors.left: attitude.right
            size: m_innerRadius*2
            vehicle: globals.activeVehicle
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}




