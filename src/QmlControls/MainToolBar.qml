import QtQuick          2.12
import QtQuick.Controls 2.4
import QtQuick.Layouts 1.11
import QtQuick.Dialogs 1.3

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.Palette     1.0
import QUAVControl.ScreenTools 1.0

Rectangle {
    id: m_root
    color: quavPal.toolbarBackground

    property int currentToolbar: flyViewToolbar

    readonly property int flyViewToolbar: 0

    property color m_mainStatusBGColor: quavPal.brandingPurple

    QUAVPalette {id: quavPal}

    /// Bottom single pixel divider
    Rectangle {
        anchors.left:   parent.left
        anchors.right:  parent.right
        anchors.bottom: parent.bottom
        height:         1
        color:          "black"
        visible:        quavPal.globalTheme === QUAVPalette.Light
    }

    Rectangle {
        anchors.fill: viewButtonRow
        visible:      currentToolbar === flyViewToolbar

        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {position: 0;                                     color: m_mainStatusBGColor}
            GradientStop {position: currentButton.x + currentButton.width; color: m_mainStatusBGColor}
            GradientStop {position: 1;                                     color: m_root.color}
        }
    }

    RowLayout {
        id:                   viewButtonRow
        anchors.bottomMargin: 1
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom
        spacing:              ScreenTools.defaultFontPixelWidth/2

        QUAVToolBarButton {
            id: currentButton
            Layout.preferredHeight: viewButtonRow.height
            icon.source: "/res/QGCLogoFull"
            logo: true
            onClicked: mainWindow.showToolSelectDialog()
        }

        MainStatusIndicator {
            Layout.preferredHeight: viewButtonRow.height
            visible:                currentToolbar === flyViewToolbar
        }
    }
}


