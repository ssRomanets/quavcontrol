import QtQuick              2.11
import QtQuick.Window        2.3
import QtQuick.Controls      2.4
import QtQuick.Controls.impl 2.4
import QtQuick.Templates     2.4 as T

import QUAVControl.ScreenTools 1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0

T.ComboBox {
    id:      control
    padding: ScreenTools.comboBoxPadding
    spacing: ScreenTools.defaultFontPixelWidth
    font.pointSize: ScreenTools.defaultFontPointSize
    font.family: ScreenTools.normalFontFamily
    implicitWidth: Math.max(
        background ? background.implicitWidth : 0,
        contentItem.implicitWidth + leftPadding + rightPadding + padding
    )
    implicitHeight: Math.max(
        background ? background.implicitHeight : 0,
        Math.max(contentItem.implicitHeight, indicator ? indicator.implicitHeight : 0) + topPadding + bottomPadding
    )
    baselineOffset: contentItem.y + text.baselineOffset
    leftPadding:    padding + (!control.mirrored || !indicator || !indicator.visible ? 0 : indicator.width + spacing)
    rightPadding:   padding + (control.mirrored || !indicator || !indicator.visible ? 0 : indicator.width)

    property bool   centeredLabel:  false
    property bool   sizeToContents: false
    property string alternateText: ""

    property var  m_quavPal: QUAVPalette {colorGroupEnabled: enabled}
    property real m_largestTextWidth: 0
    property real m_popupWidth: sizeToContents ?
                  m_largestTextWidth + itemDelegateMetrics.leftPadding + itemDelegateMetrics.rightPadding : control.width
    property bool m_onCompleted:      false

    TextMetrics {
        id:             textMetrics
        font.family:    control.font.family
        font.pointSize: control.font.pointSize
    }

    ItemDelegate {
        id:             itemDelegateMetrics
        visible:        false
        font.family:    control.font.family
        font.pointSize: control.font.pointSize
    }

    function m_adjustsizeToContents() {
        if (m_onCompleted && sizeToContents && model) {
            m_largestTextWidth = 0
            for (var i=0; i < model.length; i++) {
                textMetrics.text = model[i]
                m_largestTextWidth = Math.max(textMetrics.width, m_largestTextWidth)
            }
        }
    }

    onModelChanged: m_adjustsizeToContents()

    Component.onCompleted: {
        m_onCompleted = true
        m_adjustsizeToContents()
    }

    // The items in the popup
    delegate: ItemDelegate {
        width:  m_popupWidth
        height: Math.round(popupItemMetrics.height*1.75)

        property string m_text: control.textRole ?
                                (Array.isArray(control.model) ? modelData[control.textRole] : model[control.textRole]) : modelData

        TextMetrics {
            id:    popupItemMetrics
            font:  control.font
            text:  m_text
        }

        contentItem: Text {
            text:              m_text
            font:              control.font
            color:             control.currentIndex === index ? m_quavPal.buttonHighlightText : m_quavPal.buttonText
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            color: control.currentIndex === index ? m_quavPal.buttonHighlight : m_quavPal.button
        }

        highlighted: control.highlightedIndex === index
    }

    indicator: QUAVColoredImage {
        anchors.rightMargin:    control.padding
        anchors.right:          parent.right
        anchors.verticalCenter: parent.verticalCenter
        height:                 ScreenTools.defaultFontPixelWidth
        width:                  height
        source:                 "/qmlimages/arrow-down.png"
        color:                  m_quavPal.text
    }

    // The label of the button
    contentItem: Item {
        implicitWidth:  text.implicitWidth
        implicitHeight: text.implicitHeight

        QUAVLabel {
            id:                       text
            anchors.verticalCenter:   parent.verticalCenter
            anchors.horizontalCenter: centeredLabel ? parent.horizontalCenter : undefined
            text:                     control.alternateText === "" ? control.currentText : control.alternateText
            font:                     control.font
            color:                    m_quavPal.text
        }
    }

    background: Rectangle {
        implicitWidth:  ScreenTools.implicitComboBoxWidth
        implicitHeight: ScreenTools.implicitComboBoxHeight
        color:          m_quavPal.window
        border.color:   m_quavPal.text
    }

    popup: T.Popup {
        y:            control.height
        width:        m_popupWidth
        height:       Math.min(contentItem.implicitHeight, control.Window.height - topMargin - bottomMargin)
        topMargin:    6
        bottomMargin: 6

        contentItem: ListView {
            clip:                  true
            implicitHeight:        contentHeight
            model:                 control.delegateModel
            currentIndex:          control.highlightedIndex
            highlightMoveDuration: 0

            Rectangle {
                z: 10
                width: parent.width
                height: parent.height
                color : "transparent"
                border.color: m_quavPal.text
            }

            T.ScrollIndicator.vertical: ScrollIndicator {}
        }

        background: Rectangle {
            color: control.palette.window
        }
    }
}




