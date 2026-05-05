import QtQuick            2.3
import QtGraphicalEffects 1.0

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0
import QUAVControl.Palette     1.0

Item {
    id: root
    width: size
    height: size

    property real size:               m_defaultSize
    property var  vehicle:            null

    property real m_defaultSize:      ScreenTools.defaultFontPixelHeight*10
    property real m_sizeRatio:        ScreenTools.isTinyScreen ? (size / m_defaultSize)*0.5: size / m_defaultSize
    property int  m_fontSize:         ScreenTools.defaultFontPointSize * m_sizeRatio
    property real m_heading:          vehicle ? vehicle.heading.rawValue : 0

    function isNoseUpLocked() {return m_lockNoseUpCompass}

    readonly property bool m_showAdditionalIndicatorsCompass:
        QUAVControl.settingsManager.flyViewSettings.showAdditionalIndicatorsCompass.value

    readonly property bool m_lockNoseUpCompass: QUAVControl.settingsManager.flyViewSettings.lockNoseUpCompass.value

    QUAVPalette {id: quavPal; colorGroupEnabled: enabled}

    Rectangle {
        id: borderRect
        anchors.fill: parent
        radius: width/2
        color: "transparent"
        border.color: quavPal.text
        border.width: 1
    }

    Rectangle {
        id:           instrument
        anchors.fill: parent
        radius:       width/2
        color:        "transparent"
        visible:      true

        Image {
            id:     pointer
            width:  size*0.4
            source: vehicle ? vehicle.vehicleImageCompass : ""
            mipmap: true
            sourceSize.width: width
            fillMode: Image.PreserveAspectFit
            anchors.centerIn: parent
            transform: Rotation {
                origin.x: pointer.width / 2
                origin.y: pointer.height / 2
                angle: isNoseUpLocked() ? 0 : m_heading
            }
        }

        QUAVColoredImage {
            id: compassDial
            source: "/qmlimages/compassInstrumentDial.svg"
            mipmap: true
            fillMode: Image.PreserveAspectFit
            anchors.fill: parent
            sourceSize.height: parent.height
            color: quavPal.text
            transform: Rotation {
                origin.x: compassDial.width/2
                origin.y: compassDial.height/2
                angle:    isNoseUpLocked() ? - m_heading : 0
            }
        }

        Rectangle {
            anchors.centerIn: parent
            width:            size*0.35
            height:           size*0.2
            border.color:     quavPal.text
            color:            "transparent"

            QUAVLabel {
                text:             m_headingString3
                font.family:      ScreenTools.normalFontFamily
                font.pointSize:   m_fontSize < 8 ? 8 : m_fontSize
                color:            quavPal.text
                anchors.centerIn: parent

                property string m_headingString:  vehicle ? m_heading.toFixed(0) : "OFF"
                property string m_headingString2: m_headingString.length === 1 ? "0" + m_headingString : m_headingString
                property string m_headingString3: m_headingString2.length === 2 ? "0" + m_headingString2 : m_headingString2
            }
        }
    }
}
