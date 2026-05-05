import QtQuick          2.3
import QtQuick.Controls 2.12
import QtQuick.Controls.Styles  1.4

import QUAVControl.Palette       1.0
import QUAVControl.ScreenTools   1.0

Button {
    id: control
    hoverEnabled: !ScreenTools.isMobile
    topPadding: m_verticalPadding
    bottomPadding: m_verticalPadding
    leftPadding: m_horizontalPadding
    rightPadding: m_horizontalPadding
    focusPolicy: Qt.ClickFocus

    property bool primary:          false
    property real pointSize:        ScreenTools.defaultFontPointSize
    property bool showBorder:       quavPal.globalTheme === QUAVPalette.Light
    property bool iconLeft:         false
    property real backRadius:       0
    property real heightFactor:     0.5
    property real fontWeight:       Font.Normal
    property string iconSource

    property bool m_showHighlight: pressed | hovered | checked

    property int m_horizontalPadding: ScreenTools.defaultFontPixelWidth
    property int m_verticalPadding:   Math.round(ScreenTools.defaultFontPixelHeight * heightFactor)

    QUAVPalette { id: quavPal; colorGroupEnabled: enabled}

    background: Rectangle {
        id: backRect
        implicitWidth: ScreenTools.implicitButtonWidth
        implicitHeight: ScreenTools.implicitButtonHeight
        radius: backRadius
        border.width: showBorder ? 1 : 0
        border.color: quavPal.buttonText
        color: m_showHighlight ? quavPal.buttonHighlight : (primary ? quavPal.primaryButton : quavPal.button)
    }

    contentItem: Item {
        implicitWidth: text.implicitWidth + icon.width
        implicitHeight: text.implicitHeight
        baselineOffset: text.y + text.baselineOffset

        QUAVColoredImage {
            id: icon
            source: control.iconSource
            height: source === "" ? 0 : text.height
            width:  height
            color:  text.color
            fillMode: Image.PreserveAspectFit
            sourceSize.height: height
            anchors.left: control.iconLeft ? parent.left : undefined
            anchors.leftMargin: control.iconLeft ? ScreenTools.defaultFontPixelWidth : undefined
            anchors.right: control.iconLeft ? parent.right : undefined
            anchors.rightMargin: control.iconLeft ? ScreenTools.defaultFontPixelWidth : undefined
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            id: text
            anchors.centerIn: parent
            antialiasing:     true
            text:             control.text
            font.pointSize:   pointSize
            font.family:      ScreenTools.normalFontFamily
            font.weight:      fontWeight
            color:            m_showHighlight ?
                              quavPal.buttonHighlightText :
                              (primary ? quavPal.primaryButtonText : quavPal.buttonText)
        }
    }
}
