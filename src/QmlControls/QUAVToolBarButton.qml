import QtQuick          2.3
import QtQuick.Controls 2.4

import QUAVControl              1.0
import QUAVControl.Controls     1.0
import QUAVControl.Palette      1.0
import QUAVControl.ScreenTools  1.0

// Important Note: Toolbar buttons must manage their checked state manually in order to support
// view switch prevention. This means they can't be checkable or autoExclusive.

Button {
    id:           button
    height:       ScreenTools.defaultFontPixelHeight*3
    leftPadding:  m_horizontalMargin
    rightPadding: m_horizontalMargin
    checkable:    false

    property bool logo: false
    property real m_horizontalMargin: ScreenTools.defaultFontPixelWidth

    onCheckableChanged: checkable = false

    background: Rectangle {
        anchors.fill: parent
        color:        button.checked ? quavPal.buttonHighlight : Qt.rgba(0,0,0,0)
        border.color: "red"
        border.width: 0
    }

    contentItem: Row {
        spacing: ScreenTools.defaultFontPixelWidth
        anchors.verticalCenter: button.verticalCenter
        QUAVColoredImage {
            id:                     m_icon
            height:                 ScreenTools.defaultFontPixelHeight * 2
            width:                  height
            sourceSize.height:      parent.height
            fillMode:               Image.PreserveAspectFit
            color:                  logo ? "transparent" : (button.checked ? quavPal.buttonHighlightText : quavPal.buttonText)
            source:                 button.icon.source
            anchors.verticalCenter: parent.verticalCenter
        }
        Label {
            id:                     m_label
            visible:                text !== ""
            text:                   button.text
            color:                  button.checked ? quavPal.buttonHighlightText : quavPal.buttonText
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}





