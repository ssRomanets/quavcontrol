import QtQuick 2.0
import QtMultimedia 5.4

FocusScope {
    property Camera camera
    id : captureControls

    Rectangle {
        id: buttonPaneShadow
        width:  200
        height: 30
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.left: parent.left
        color: Qt.rgba(0.08, 0.08, 0.08, 1)

        Column {
            id: bottomColumn
            CameraListButton {
                model: QtMultimedia.availableCameras
                onValueChanged: captureControls.camera.deviceId = value
            }
        }
    }
}
