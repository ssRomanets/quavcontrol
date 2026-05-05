import QtQuick 2.3
import QtQuick.Window 2.2
import QtQuick.Controls 1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

Rectangle {
    id:    m_root
    color: quavPal.window
    z:     QUAVControl.zOrderTopMost

    signal popout()

    QUAVPalette {id: quavPal; colorGroupEnabled: true}

    ExclusiveGroup {id: setupButtonGroup}

    readonly property real m_defaultTextHeight: ScreenTools.defaultFontPixelHeight
    readonly property real m_defaultTextWidth:  ScreenTools.defaultFontPixelWidth
    readonly property real m_horizontalMargin:  m_defaultTextWidth/2
    readonly property real m_verticalMargin:    m_defaultTextHeight/2
    readonly property real m_buttonWidth:       m_defaultTextWidth*18

    QUAVFlickable {
        id:                 buttonScroll
        width:              buttonColumn.width
        anchors.topMargin:  m_defaultTextHeight/2
        anchors.top:        parent.top
        anchors.bottom:     parent.bottom
        anchors.leftMargin: m_horizontalMargin
        anchors.left:       parent.left
        contentHeight:      buttonColumn.height
        flickableDirection: Flickable.VerticalFlick
        clip:               true

        Column {
            id: buttonColumn
            width: m_maxButtonWidth
            spacing: m_defaultTextHeight/2

            property real m_maxButtonWidth: 0

            Component.onCompleted: reflowWidths()

            function reflowWidths() {
                buttonColumn.m_maxButtonWidth = 0
                for (var i = 0; i < children.length; i++) {
                    buttonColumn.m_maxButtonWidth = Math.max(buttonColumn.m_maxButtonWidth, children[i].width)
                }
                for (var j = 0; j < children.length; j++) {
                    children[j].width = buttonColumn.m_maxButtonWidth
                }
            }

            Repeater {
                id: buttonRepeater
                model: QUAVControl.corePlugin ? QUAVControl.corePlugin.analyzePages : []

                //Component.onCompleted: itemAt(0).checked = true

                SubMenuButton {
                    id: subMenu
                    imageResource:  modelData.icon
                    setupIndicator: false
                    exclusiveGroup: setupButtonGroup
                    text:           modelData.title

                    onClicked: {
                        panelLoader.source = modelData.url
                        checked            = true
                    }
                }
            }
        }
    }

    Rectangle {
        id: divider
        anchors.topMargin:    m_verticalMargin
        anchors.bottomMargin: m_verticalMargin
        anchors.leftMargin:   m_horizontalMargin
        anchors.left:         buttonScroll.right
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom
        width:                1
        color:                quavPal.windowShade
    }

    Loader {
        id:                   panelLoader
        anchors.topMargin:    m_verticalMargin
        anchors.bottomMargin: m_verticalMargin
        anchors.leftMargin:   m_horizontalMargin
        anchors.rightMargin:  m_horizontalMargin
        anchors.left:         divider.right
        anchors.right:        parent.right
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom
        source:               "LogDownloadPage.qml"

        property string title

        Connections {
            target: panelLoader.item
            function onPopout() {mainWindow.createrWindowedAnalyzePage(panelLoader.title, panelLoader.source)}
        }
    }

}
