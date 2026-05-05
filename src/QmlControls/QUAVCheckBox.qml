import QtQuick                 2.3
import QtQuick.Controls        1.2
import QtQuick.Controls.Styles 1.4

import QUAVControl.Palette 1.0
import QUAVControl.ScreenTools 1.0

CheckBox {
    property color textColor: m_quavPal.text
    property bool  textBold:  false

    property var m_quavPal: QUAVPalette { colorGroupEnabled: enabled}
    property bool m_noText: text === ""

    activeFocusOnPress: true

    style: CheckBoxStyle {
        spacing: m_noText ? 0 : ScreenTools.defaultFontPixelWidth *0.25

        label: Item {
            implicitWidth:  m_noText ? 0 : text.implicitWidth + ScreenTools.defaultFontPixelWidth*0.25
            implicitHeight: m_noText ? 0 : Math.max(text.implicitHeight, ScreenTools.checkBoxIndicatorSize)
            baselineOffset: text.baselineOffset

            Text {
                id:               text
                text:             control.text
                font {
                    family:    "Helvetica"
                    pointSize: 12
                    bold:    false
                }
                color:            textColor
                anchors.centerIn: parent
            }
        }

        indicator: Item {
            implicitWidth: ScreenTools.checkBoxIndicatorSize
            implicitHeight: implicitWidth

            Rectangle {
                anchors.fill: parent
                color:        m_quavPal.text
                border.color: m_quavPal.text
                border.width: 1
                opacity:      control.checkedState === Qt.PartiallyChecked ? 0.5 : 1

                QUAVColoredImage {
                    source:            "/qmlimages/checkbox-check.svg"
                    color:             "black"
                    opacity:           control.checkedState === Qt.Checked ? (control.enabled ? 1 : 0.5) : 0
                    mipmap:            true
                    fillMode:          Image.PreserveAspectFit
                    width:             parent.width*0.75
                    height:            width
                    sourceSize.height: height
                    anchors.centerIn:  parent
                }
            }
        }
    }
}
