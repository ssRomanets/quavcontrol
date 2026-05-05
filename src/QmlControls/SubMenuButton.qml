import QtQuick                  2.3
import QtQuick.Controls         1.2
import QtQuick.Controls.Styles  1.4
import QtGraphicalEffects       1.0

import QUAVControl.Palette     1.0
import QUAVControl.ScreenTools 1.0

Button {
    id: m_rootButton
    property bool setupComplete: true
    property bool setupIndicator: true
    property var  imageColor: undefined
    property string imageResource: "/qmlimages/subMenuButtonImage.png"
    property size    sourceSize: Qt.size(ScreenTools.defaultFontPixelHeight*2, ScreenTools.defaultFontPixelHeight*2)

    text: "Button"
    activeFocusOnPress: true

    implicitHeight: ScreenTools.isTinyScreen ? ScreenTools.defaultFontPixelHeight * 3.5 : ScreenTools.defaultFontPixelHeight*2.5
    implicitWidth:  175

    onCheckedChanged: checkable = false

    style: ButtonStyle {
        id: buttonStyle

        QUAVPalette {
            id: quavPal
            colorGroupEnabled: control.enabled
        }

        property bool showHighlight: control.pressed | control.checked

        background: Rectangle {
            id: innerRect
            color: showHighlight ? quavPal.buttonHighlight : quavPal.windowShade

            implicitWidth: titleBar.x + titleBar.contentWidth + ScreenTools.defaultFontPixelWidth

            QUAVColoredImage {
                id: image
                anchors.leftMargin: ScreenTools.defaultFontPixelWidth
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: ScreenTools.defaultFontPixelHeight*2
                height: ScreenTools.defaultFontPixelHeight*2
                fillMode: Image.PreserveAspectFit
                mipmap: true
                color: imageColor ? imageColor : (control.setupComplete ? quavPal.button : "red")
                source: control.imageResource
                sourceSize: m_rootButton.sourceSize
            }

            QUAVLabel {
                id: titleBar
                anchors.leftMargin:     ScreenTools.defaultFontPixelWidth
                anchors.left:           image.right
                anchors.verticalCenter: parent.verticalCenter
                verticalAlignment:      TextEdit.AlignVCenter
                color:                  showHighlight ? quavPal.buttonHighlightText : quavPal.buttonText
                text:                   control.text
            }
        }

        label : Item {}
    }
}
