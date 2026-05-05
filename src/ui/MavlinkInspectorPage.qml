import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs  1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.Controllers 1.0
import QUAVControl.ScreenTools 1.0

AnalyzePage {
    headerComponent: headerComponent
    pageComponent:   pageComponent
    allowPopout:     true

    property var  curSystem:        controller ? controller.activeSystem : null
    property var  curMessage:       curSystem && curSystem.messages.count ? curSystem.messages.get(curSystem.selected) : null
    property int  curCompID:        0
    property real maxButtonWidth:   0

    MAVLinkInspectorController {id: controller}


    Component {
        id: headerComponent

        RowLayout {
            id: header
            anchors.left: parent.left
            anchors.right: parent.right

            QUAVLabel {
                text: qsTr("Inspect real time MAVLink messages")
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible:          curSystem ?
                                  controller.systemNames.length > 0 || curSystem.compIDsStr.length > 0 : false

                QUAVComboBox {
                    id:             systemCombo
                    model:          controller.systemNames
                    sizeToContents: true
                    visible:        controller.systemNames.length > 0
                    onActivated:    controller.setActiveSystem(controller.systems.get(index).id)

                    Connections {
                        target: controller
                        function onActiveSystemChanged() {
                            for (var systemIndex = 0; systemIndex < controller.systems.count; systemIndex++) {
                                if (controller.systems.get(systemIndex) == curSystem) {
                                    systemCombo.currentIndex = systemIndex
                                    curCompID                = 0
                                    cidCombo.currentIndex    = 0
                                    break;
                                }
                            }
                        }
                    }
                }

                QUAVComboBox {
                    id:             cidCombo
                    model:          curSystem ? curSystem.compIDsStr : []
                    sizeToContents: true
                    visible:        curSystem ? curSystem.compIDsStr.length > 0  : false
                    onActivated: {
                        if (curSystem && curSystem.compIDSStr.length > 0) {
                            if (index < 1) curCompID = 0
                            else           curCompID = curSystem.compIDs[index-1]
                        }
                    }
                }
            }
        }
    }

    Component {
        id: pageComponent

        Row {
            width:   availableWidth
            height:  availableHeight
            spacing: ScreenTools.defaultFontPixelWidth

            //-- Messages (Buttons)
            QUAVFlickable {
                id:                 buttonGrid
                flickableDirection: Flickable.VerticalFlick
                width:              maxButtonWidth
                height:             parent.height
                contentWidth:       width
                contentHeight:      buttonCol.height

                ColumnLayout {
                    id: buttonCol
                    anchors.left:  parent.left
                    anchors.right: parent.right
                    spacing:       ScreenTools.defaultFontPixelHeight * 0.5

                    Repeater {
                        model:    curSystem ? curSystem.messages : []
                        delegate: MAVLinkMessageButton {
                            text:    object.name + (!object.fieldSelected ? " *" : "")
                            compID:  object.cid
                            checked: curSystem ? (curSystem.selected === index) : false
                            messageHz: object.messageHz
                            visible:   curCompID === 0 || curCompID === compID
                            onClicked: { curSystem.selected = index}
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            //-- Message Data
            QUAVFlickable {
                id:                 messageGrid
                visible:            curMessage !== null && (curCompID === 0 || curCompID === curMessage.cid)
                flickableDirection: Flickable.VerticalFlick
                width:              parent.width - buttonGrid.width - ScreenTools.defaultFontPixelWidth
                height:             parent.height
                contentWidth:       width
                contentHeight:      messageCol.height

                Column {
                    id:      messageCol
                    width:   parent.width
                    spacing: ScreenTools.defaultFontPixelHeight*0.25

                    GridLayout {
                        columns:       2
                        columnSpacing: ScreenTools.defaultFontPixelWidth
                        rowSpacing:    ScreenTools.defaultFontPixelHeight*0.25

                        QUAVLabel {
                            text: qsTr("Message")
                            Layout.minimumWidth: ScreenTools.defaultFontPixelWidth*20
                        }
                        QUAVLabel {
                            color: quavPal.buttonHighlight
                            text:  curMessage ?
                                   curMessage.name + ' (' + curMessage.id + ') ' + curMessage.messageHz.toFixed(1) + 'Hz' : ""
                        }

                        QUAVLabel {text: qsTr("Component:")}
                        QUAVLabel {text: curMessage ? curMessage.cid : ""}

                        QUAVLabel {text: qsTr("Count:")}
                        QUAVLabel {text: curMessage ? curMessage.count : ""}
                    }

                    Item { height: ScreenTools.defaultFontPixelHeight; width: 1}

                    GridLayout {
                        id:      msgInfoGrid
                        columns: 3
                        columnSpacing: ScreenTools.defaultFontPixelWidth * 0.25
                        rowSpacing:    ScreenTools.defaultFontPixelHeight * 0.25
                        width:         parent.width

                        QUAVLabel { text: qsTr("Name")}
                        QUAVLabel { text: qsTr("Value")}
                        QUAVLabel { text: qsTr("Type")}

                        //---------------------------------------------------------
                        Rectangle {
                            Layout.columnSpan: 3
                            Layout.fillWidth:  true
                            height:            1
                            color:             quavPal.text
                        }

                        //---------------------------------------------------------
                        Repeater {
                            model: curMessage ? curMessage.fields : []
                            delegate: QUAVLabel {
                                Layout.row: index + 2
                                Layout.column: 0
                                Layout.minimumWidth: ScreenTools.defaultFontPixelWidth*20
                                text: object.name
                            }
                        }

                        Repeater {
                            model: curMessage ? curMessage.fields : []
                            delegate : QUAVLabel {
                                Layout.row:          index+2
                                Layout.column:       1
                                Layout.minimumWidth: msgInfoGrid.width*0.25
                                Layout.maximumWidth: msgInfoGrid.width*0.25
                                text:                object.value
                                elide:               Text.ElideRight
                            }
                        }

                        Repeater {
                            model: curMessage ? curMessage.fields : []
                            delegate: QUAVLabel {
                                Layout.row:          index+2
                                Layout.column:       2
                                Layout.minimumWidth: ScreenTools.defaultFontPixelWidth*10
                                text:                object.type
                                elide:               Text.ElideRight
                            }
                        }
                    }
                }
            }
        }
    }
}
