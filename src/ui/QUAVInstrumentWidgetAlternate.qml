import QtQuick         2.3

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0
import QUAVControl.FlightMap   1.0
import QUAVControl.Palette     1.0

Rectangle {
    id: root
    color: QUAVControl.globalPalette.window

    property real m_outerMargin: (width*0.05)/2
    property real m_outerRadius: width/2
    property real m_innerRadius: m_outerRadius - m_outerMargin

    QUAVAttitudeWidget {
        id:                       attitude
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin:        m_outerMargin
        anchors.top:              parent.top
        size:                     m_innerRadius*2
        vehicle:                  null
    }

    QUAVCompassWidget {
        id: compass
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin:        m_outerMargin*2
        anchors.top:              attitude.bottom
        size:                     m_innerRadius*2
        vehicle:                  null
    }
}
