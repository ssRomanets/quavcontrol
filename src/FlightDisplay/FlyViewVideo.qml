import QtQuick 2.12

import QUAVControl 1.0

Item {
    id:         m_root

    //-- UVC Video (USB Camera or Video Device)
    Loader {
        id: cameraLoader
        anchors.fill: parent
        visible: true
        source: globals.cameraAct ? "qrc:/qml/FlightDisplayViewUVC.qml" : "qrc:/qml/FlightDisplayViewUVF.qml"
    }
}
