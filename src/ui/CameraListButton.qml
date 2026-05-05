import QtQuick 2.0

Item {
    id: cameraListButton
    property alias value : popup.currentValue
    property alias model : popup.model

    width : 200
    height: 30
    visible: model.length > 0

    CameraButton {
        anchors.fill: parent
        text: popup.currentItem != null ? popup.currentItem.displayName : ""

        onClicked: popup.toggle()
    }

    CameraListPopup {
        id: popup
        anchors.right: parent.right
        anchors.top: parent.bottom
        visible: opacity > 0

        onSelected: popup.toggle()
    }
}
