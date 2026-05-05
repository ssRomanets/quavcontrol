import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

Rectangle {
    id: setupView
    color: quavPal.window
    z: QUAVControl.zOrderTopMost

    QUAVPalette {id: quavPal; colorGroupEnabled: true}

    ExclusiveGroup {id: setupButtonGroup}

    readonly property real m_defaultTextHeight: ScreenTools.defaultFontPixelHeight
    readonly property real m_defaultTextWidth:  ScreenTools.defaultFontPixelWidth
    readonly property real m_horizontalMargin:  m_defaultTextWidth/2
    readonly property real m_verticalMargin:    m_defaultTextHeight/2

    property var m_corePlugin: QUAVControl.corePlugin

    function showSummaryPanel() {
        if (mainWindow.preventViewSwitch()) { return;}
        m_showSummaryPanel()
    }

    function m_showSummaryPanel() {
        panelLoader.setSourceComponent(noComponentsVehicleSummaryComponent)
        summaryButton.checked = true
    }

    function showPanel(button, qmlSource) {
        if (mainWindow.preventViewSwitch()) {return}
        button.checked = true
        panelLoader.setSource(qmlSource)
    }

    Component.onCompleted: m_showSummaryPanel()

    Component {
        id: noComponentsVehicleSummaryComponent
        Rectangle {
            color: quavPal.windowShade
            QUAVLabel {
                anchors.margins: m_defaultTextWidth*2
                anchors.fill:    parent
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pointSize: ScreenTools.mediumFontPointSize
                text:                   qsTr("%1 does not currently support setup of your vehicle type. ").arg(QUAVControl.appName) +
                                        "If your vehicle is already configured you can still Fly."
            }

        }
    }

    QUAVFlickable {
        id: buttonScroll
        width: buttonColumn.width
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: m_horizontalMargin
        anchors.left: parent.left
        contentHeight: buttonColumn.height
        flickableDirection: Flickable.VerticalFlick
        clip: true

        ColumnLayout {
            id: buttonColumn
            spacing: m_defaultTextHeight/2

            SubMenuButton {
                id: summaryButton
                imageResource: "/qmlimages/VehicleSummaryIcon.png"
                setupIndicator: false
                checked: true
                exclusiveGroup:     setupButtonGroup
                text: qsTr("Summary")
                Layout.fillWidth: true

                onClicked: showSummaryPanel()
            }

            SubMenuButton {
                id: firmwareButton
                imageResource:      "/qmlimages/FirmwareUpgradeIcon.png"
                setupIndicator: false
                visible:            !ScreenTools.isMobile && m_corePlugin.options.showFirmwareUpgrade
                exclusiveGroup:     setupButtonGroup
                text: qsTr("Firmware")
                Layout.fillWidth: true

                onClicked: showPanel(this, "FirmwareUpgrade.qml")
            }
        }
    }

    Rectangle {
        id: divider
        anchors.topMargin:    m_verticalMargin
        anchors.bottomMargin: m_verticalMargin
        anchors.left:         buttonScroll.right
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom
        width:                1
        color:                quavPal.windowShade
    }

    Loader {
        id: panelLoader
        anchors.topMargin:    m_verticalMargin
        anchors.bottomMargin: m_verticalMargin
        anchors.leftMargin:   m_horizontalMargin
        anchors.rightMargin:  m_horizontalMargin
        anchors.left:         divider.right
        anchors.right:        parent.right
        anchors.top:          parent.top
        anchors.bottom:       parent.bottom

        function setSource(source, vehicleComponent) {
            panelLoader.source = ""
            panelLoader.vehicleComponent = vehicleComponent
            panelLoader.source = source
        }

        function setSourceComponent(sourceComponent, vehicleComponent) {
            panelLoader.sourceComponent  = undefined
            panelLoader.vehicleComponent = vehicleComponent
            panelLoader.sourceComponent  = sourceComponent
        }

        property var vehicleComponent
    }
}
