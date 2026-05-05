import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs  1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

Item {
    id: m_screenTools
    enabled: !m_disableDueToArmed && !m_disableDueToFlying

    property  alias  pageComponent:   pageLoader.sourceComponent
    property  string pageName:        vehicleComponent ? vehicleComponent.name : ""
    property  string pageDescription: vehicleComponent ? vehicleComponent.description : ""
    property  real   availableWidth:  width - pageLoader.x
    property  real   availableHeight: height - pageLoader.x
    property  bool   showAdvanced:    false
    property  alias  advanced:        advancedCheckBox.checked

    property bool m_vehicleIsRover:    globals.activeVehicle ? globals.activeVehicle.rover: false
    property bool m_vehicleArmed:      globals.activeVehicle ? globals.activeVehicle.armed: false
    property bool m_vehicleFlying:     globals.activeVehicle ? globals.activeVehicle.flying: false
    property bool m_disableDueToArmed: vehicleComponent ? (!vehicleComponent.allowSetupWhileArmed && m_vehicleArmed) : false

    property bool m_disableDueToFlying: vehicleComponent ? (!m_vehicleIsRover && !vehicleComponent.allowSetupWhileArmed && m_vehicleFlying) : false

    property string m_disableReason: m_disableDueToArmed ? qsTr("armed") : qsTr("flying")
    property real   m_margins:       ScreenTools.defaultFontPixelHeight*0.5
    property string m_pageTitle:     qsTr("%1 Setup").arg(pageName)

    Component.onCompleted: {
        if (pageLoader.item && pageLoader.item.setupPageCompleted) {
            pageLoader.item.setupPageCompleted()
        }
    }


    QUAVFlickable {
        anchors.fill: parent
        contentWidth: Math.max(availableWidth, pageLoader.x + pageLoader.item.width)
        contentHeight: Math.max(availableHeight, pageLoader.y + pageLoader.item.height)
        clip: true

        RowLayout {
            id:              headingRow
            width:           availableWidth
            spacing:         m_margins
            layoutDirection: Qt.RightToLeft

            QUAVCheckBox {
                id:      advancedCheckBox
                text:    qsTr("Advanced")
                visible: showAdvanced
            }

            ColumnLayout {
                spacing: m_margins
                Layout.fillWidth: true

                QUAVLabel {
                    Layout.fillWidth: true
                    font.pointSize:   ScreenTools.largeFontPointSize
                    text:             !setupView.enabled ? m_pageTitle + "<font color=\"red\">" + qsTr(" (Disabled while the vehicle is %1)").arg(_disableReason) + "</font>" : m_pageTitle
                    visible:          !ScreenTools.isShortScreen
                }

                QUAVLabel {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: pageDescription
                    visible: pageDescription !== "" && !ScreenTools.isShortScreen
                }
            }
        }

        Loader {
            id: pageLoader
            anchors.topMargin: m_margins
            anchors.top: headingRow.bottom
        }

        // Overlay to display when vehicle is armed and this setup page needs to be disabled
        Rectangle {
            visible:      !setupView.enabled
            anchors.fill: parent
            color:        "black"
            opacity:      0.5
        }
    }
}














