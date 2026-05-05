import QtQuick          2.12
import QtQuick.Controls 2.4
import QtQuick.Layouts  1.12
import QtQuick.Dialogs  1.3

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.Palette     1.0
import QUAVControl.ScreenTools 1.0

Popup {
    id:               m_root
    parent:           Overlay.overlay
    anchors.centerIn: parent
    width:            mainColumnLayout.width + (padding*2)
    height:           mainColumnLayout.y + mainColumnLayout.height + padding
    padding:          2
    modal:            true
    focus:            true

    property string title
    property var    buttons:     null
    property bool acceptAllowed: acceptButton.visible
    property bool rejectAllowed: rejectButton.visible
    property bool destroyOnClose: true
    property bool preventClose: false

    signal accepted
    signal rejected

    property var m_pal:               QUAVControl.globalPalette
    property real m_frameSize:        ScreenTools.defaultFontPixelWidth
    property real m_contentMargin:    ScreenTools.defaultFontPixelHeight/2
    property real m_popupDoubleInset: ScreenTools.defaultFontPixelHeight*2
    property real m_maxContentWidth:  parent.width - m_popupDoubleInset
    property real m_maxContentHeight: parent.height - titleRowLayout.height - m_popupDoubleInset

    background: Item {
        Rectangle {
            anchors.left:   parent.left
            anchors.top:    parent.top
            width:          m_frameSize
            height:         m_frameSize
            color:          m_pal.text
            visible:        enabled
        }

        Rectangle {
            anchors.right:  parent.right
            anchors.top:    parent.top
            width:          m_frameSize
            height:         m_frameSize
            color:          m_pal.text
            visible:        enabled
        }

        Rectangle {
            anchors.left:   parent.left
            anchors.bottom: parent.bottom
            width:          m_frameSize
            height:         m_frameSize
            color:          m_pal.text
            visible:        enabled
        }

        Rectangle {
            anchors.right:  parent.right
            anchors.bottom: parent.bottom
            width:          m_frameSize
            height:         m_frameSize
            color:          m_pal.text
            visible:        enabled
        }

        Rectangle {
            anchors.margins:    m_root.padding
            anchors.fill:       parent
            color:              m_pal.window
        }
    }

    Component.onCompleted: {
        // The last child item will be the true dialog content.
        // Re-Parent it to the right place in the ui hierarchy.
        contentChildren[contentChildren.length-1].parent = dialogContentParent
    }

    onAboutToShow: setupDialogButtons(buttons)

    onClosed: {
        Qt.inputMethod.hide()
        if (destroyOnClose){ m_root.destroy() }
    }

    function m_accept() {
        if (acceptAllowed) {
            accepted()
            if (preventClose) {
                preventClose = false
            } else {
                close()
            }
        }
    }

    function m_reject() {
        if (rejectAllowed) {
            rejected()
            if (preventClose) {
                preventClose = false
            } else {
                close()
            }
        }
    }

    function setupDialogButtons(buttons) {

        acceptButton.visible = false
        rejectButton.visible = false

        // Accept role buttons
        if (buttons & StandardButton.Ok) {
            acceptButton.text = qsTr("Ok")
            acceptButton.visible = true
        } else if (buttons & StandardButton.Yes) {
            acceptButton.text = qsTr("Yes")
            acceptButton.visible = true
        }

        if (buttons & StandardButton.No) {
            rejectButton.text = qsTr("No")
            rejectButton.visible = true
        } else if (buttons & StandardButton.Cancel) {
            rejectButton.text = qsTr("Cancel")
            rejectButton.visible = true
        }
    }

    Rectangle {
        width: titleRowLayout.width
        height: titleRowLayout.height
        color: quavPal.windowShade
    }

    QUAVPalette { id: quavPal; colorGroupEnabled: parent.enabled}

    ColumnLayout {
        id: mainColumnLayout
        spacing: m_contentMargin/2

        RowLayout {
            id:               titleRowLayout
            Layout.fillWidth: true

            QUAVLabel {
                Layout.margins:    ScreenTools.defaultFontPixelWidth
                Layout.fillWidth:  true
                text:              m_root.title
                font.pointSize:     ScreenTools.mediumFontPointSize
                verticalAlignment: Text.AlignVCenter
            }

            QUAVButton {
                id: rejectButton
                primary: true
                onClicked: m_reject()
            }

            QUAVButton {
                id: acceptButton
                primary: true
                onClicked: m_accept()
            }
        }

        QUAVFlickable {
            id: mainFlickable
            Layout.preferredWidth: Math.min(Math.max(marginItem.width, mainColumnLayout.width), m_maxContentWidth)
            Layout.preferredHeight: Math.min(marginItem.height, m_maxContentHeight)
            contentWidth: marginItem.width
            contentHeight: marginItem.height

            Item {
                id: marginItem
                width: dialogContentParent.width + (m_contentMargin*2)
                height: dialogContentParent.height + m_contentMargin

                Item {
                    id: dialogContentParent
                    x:  m_contentMargin
                    width: childrenRect.width
                    height: childrenRect.height
                    focus: true

                    Keys.onReleased: {
                        if (event.key === Qt.Key_Escape) {
                            m_reject()
                            event.accepted = true
                        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                            m_accept()
                            event.accepted = true
                        }
                    }
                }
            }
        }
    }
}
