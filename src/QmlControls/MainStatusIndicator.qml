import QtQuick         2.11
import QtQuick.Layouts 1.11

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

RowLayout {
    id:      m_root
    spacing: 0

    property var m_activeVehicle: QUAVControl.multiVehicleManager.activeVehicle
    property bool m_healthAndArmingChecksSupported: m_activeVehicle ? m_activeVehicle.healthAndArmingCheckReport.supported : false

    QUAVLabel {
        id: mainStatusLabel
        text: mainStatusText()
        font.pointSize: ScreenTools.largeFontPointSize

        property string m_notReadyToFlyText: qsTr("Not Ready")
        property string m_disconnectedText: qsTr("Disconnected")

        function mainStatusText() {
            if (m_activeVehicle) {
                if (m_healthAndArmingChecksSupported) {
                    m_mainStatusBGColor = "red"
                    return mainStatusLabel.m_notReadyToFlyText
                } else if (m_activeVehicle.readyToFlyAvailable) {
                    if (m_activeVehicle.readyToFly) {
                        m_mainStatusBGColor = "green"
                        return mainStatusLabel.m_notReadyToFlyText
                    } else {
                        m_mainStatusBGColor = "yellow"
                        return mainStatusLabel.m_notReadyToFlyText
                    }
                }
                else {
                    m_mainStatusBGColor = "yellow"
                    return mainStatusLabel.m_notReadyToFlyText
                }
            }
            else {
                m_mainStatusBGColor = quavPal.brandingPurple
                return mainStatusLabel.m_disconnectedText
            }
        }
    }
}
