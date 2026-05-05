import QtQuick 2.13
import QtQuick.Controls 1.6
import QtQuick.Controls.Styles 1.4
import QtQuick.Dialogs 1.2
import QtQuick.Layouts 1.3

import QUAVControl 1.0
import QUAVControl.Controls 1.0
import QUAVControl.Palette 1.0
import QUAVControl.Controllers 1.0
import QUAVControl.ScreenTools 1.0

SetupPage {
    id:            firmwarePage
    pageComponent: firmwarePageComponent
    pageName:      qsTr("Firmware")

    QUAVPalette { id: quavPal }

    Component {
        id: firmwarePageComponent

        ColumnLayout {
            id: columnLayout;
            width: availableWidth
            height: availableHeight
            spacing: ScreenTools.defaultFontPixelHeight

            // User visible strings
            readonly property string welcomeText:       qsTr("%1 can upgrade the firmware on Pixhawk devices, SiK Radios and PX4 Flow Smart Cameras.").arg(QUAVControl.appName)
            readonly property string welcomeTextSingle: qsTr("Update the autopilot firmware to the latest version")
            readonly property string plugInText:        qsTr("Plug in your device via USB to start firmware upgrade.")
            readonly property string flashFailText:     qsTr("If upgrade failed, make sure to connect ") + qsTr("directly") + qsTr(" to a powered USB port on your computer, not through a USB hub. ") +
                                                        qsTr("Also make sure you are only powered via USB ") + qsTr("not battery") + "."

            readonly property string quavUnplugText1:    qsTr("All %1 connections to vehicles must be ").arg(QUAVControl.appName) + qsTr(" disconnected ") + qsTr("prior to firmware upgrade.")
            readonly property string quavUnplugText2:    qsTr("Please unplug your Pixhawk and/or Radio from USB.")

            property bool initialBoardSearch: true

            property bool m_singleFirmwareMode: QUAVControl.corePlugin.options.firmwareUpgradeSinglURL.length != 0

            function setupPageCompleted() { controller.startBoardSearch() }

            function functionDataGetting(outputData) {
                statusTextArea.text += "\n" + outputData
            }

            FirmwareUpgradeController {
                id: controller

                property var activeVehicle: QUAVControl.multiVehicleManager.activeVehicle

                onActiveVehicleChanged: {
                    if (!globals.activeVehicle) {
                        statusTextArea.text += "\n" + "onActiveVehicleChanged" + " " + plugInText
                    }
                }

                onNoBoardFound: {
                    initialBoardSearch = false
                    if (!QUAVControl.multiVehicleManager.activeVehicleAvailable) {
                        statusTextArea.text  += "\n" + "onNoBoardFound" + " " + plugInText
                    }
                }

                onBoardGone: {
                    initialBoardSearch = false
                    if (!QUAVControl.multiVehicleManager.activeVehicleAvailable) {
                        statusTextArea.text += "\n"  + "onBoardGone" + " " +  plugInText
                    }
                }

                onBoardFound: {
                    if (initialBoardSearch) {
                        statusTextArea.text += "\n" + quavUnplugText1
                        statusTextArea.text += "\n" + quavUnplugText2

                        var availableDevices = controller.availableBoardsName()
                        if (availableDevices.length > 1) {
                            statusTextArea.text += "\n" + qsTr("Multiple devices detected! Remove all detected devices to perform the firmware upgrade.")
                            statusTextArea.text += "\n" + qsTr("Detected [%1]: ").arg(availableDevices.length) + availableDevices.join(", ")
                        }
                        if (QUAVControl.multiVehicleManager.activeVehicle) {
                        //    QUAVControl.multiVehicleManager.activeVehicle.vehicleLinkManager.autoDisconnect = true
                        }

                    } else {
                        statusTextArea.text += "\n" + qsTr("Found device" + ": " + controller.boardType)
                    }
                }

                onShowFirmwareSelectDlg: {firmwareSelectDialogComponent.createObject(mainWindow).open()}
                
                onError: { statusTextArea.text += "\n" + flashFailText}
            }
            
            Component {
                id: firmwareSelectDialogComponent
                
                QUAVPopupDialog {
                    id : firmwareSelectDialog
                    title: qsTr("Firmware Setup")
                    buttons: StandardButton.Ok | StandardButton.Cancel
                }
            }

            ProgressBar {
                id: progressBar
                Layout.preferredWidth: parent.width
                visible: ! flashBootloaderButton.visible
            }

            QUAVButton {
                id: flashBootloaderButton
                text: qsTr("Flash ChibiOS Bootloader")
                visible: firmwarePage.advanced
                onClicked: {}
            }

            TextArea {
                id:                    statusTextArea
                Layout.preferredWidth: parent.width
                Layout.fillHeight:  true
                readOnly:           true
                frameVisible:       false
                font.pointSize:     ScreenTools.defaultFontPointSize
                text:               m_singleFirmwareMode ? welcomeTextSingle : welcomeText

                style: TextAreaStyle {
                    textColor:          quavPal.text
                    backgroundColor:    quavPal.windowShade
                }
            }

            Component.onCompleted: {
                controller.signalDataTransit.connect(functionDataGetting)
            }
        }
    }
}
