import QtQuick 2.0

Item {
    id: button

    signal clicked

    property string text
    property color color: "white"

    width : 200
    height: 30

    Rectangle {
        id: rectButton;
        anchors.fill: button
        color: "#888888"

        MouseArea {
            id: mouseRegion
            anchors.fill: rectButton
            onClicked: { button.clicked(); }
        }
        Text {
            id: btnText
            anchors.fill: rectButton
            anchors.margins: 5
            text: button.text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            color: button.color
            font.bold: true
            style: Text.Raised
            styleColor: "black"
            font.pixelSize: 14
        }
    }
}
