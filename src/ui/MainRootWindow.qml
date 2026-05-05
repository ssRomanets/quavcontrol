import QtQuick                  2.11
import QtQuick.Controls         2.4
import QtQuick.Controls         1.4

import QtQuick.Controls.Styles  1.4
import QtQuick.Controls.Private 1.0
import QtQuick.Dialogs          1.3
import QtQuick.Layouts          1.11
import QtQuick.Window           2.11

import QUAVControl               1.0
import QUAVControl.Palette       1.0
import QUAVControl.Controls      1.0
import QUAVControl.ScreenTools   1.0
import QUAVControl.FlightDisplay 1.0

/// @brief Native QML top level window
/// All properties defined here are visible to all QML pages.
ApplicationWindow {
    id:             mainWindow

    visible:        true

    property string cameraResolution : "640x480";

    signal signalMapFullNameChanged(mapFullName: string)

    Component.onCompleted: {
        minimumWidth  = ScreenTools.isMobile ? Screen.width  : Math.min(250 * Screen.pixelDensity, Screen.width)
        minimumHeight = ScreenTools.isMobile ? Screen.height : Math.min(150 * Screen.pixelDensity, Screen.height)

        width   = ScreenTools.isMobile ? Screen.width  : Math.min(250 * Screen.pixelDensity, Screen.width)
        height  = ScreenTools.isMobile ? Screen.height : Math.min(150 * Screen.pixelDensity, Screen.height)

        maximumWidth  = ScreenTools.isMobile ? Screen.width  : Math.min(250 * Screen.pixelDensity, Screen.width)
        maximumHeight = ScreenTools.isMobile ? Screen.height : Math.min(150 * Screen.pixelDensity, Screen.height)
    }

    onWidthChanged:  { cameraResolution = width.toString()+"x"+height.toString() }
    onHeightChanged: { cameraResolution = width.toString()+"x"+height.toString() }

    property var m_rgPreventViewSwitch: [false]

    //-- Global Scope Variables
    QtObject {
        id: globals

        readonly property var    activeVehicle:  QUAVControl.multiVehicleManager.activeVehicle
                 property bool   videoOnWindow:  false
                 property bool   telemOnVideo:   true
                 property bool   cameraAct:      true
                 property string videoFileName:  ""
    }

    QUAVCheckBox {
        id: checkBoxCameraAct
        y: 55
        x: parent.width - checkBoxCameraAct.implicitWidth - 600
        z: 2
        text: "camera act"

        checked:            true
        onClicked:          {globals.cameraAct = checkBoxCameraAct.checked}
    }

    QUAVCheckBox {
        id: checkBoxTelemOnVideo
        y: 55
        x: parent.width - checkBoxTelemOnVideo.implicitWidth - 420
        z: 2
        text: "telem on video"

        checked:            true
        onClicked:          {globals.telemOnVideo = checkBoxTelemOnVideo.checked}
    }

    ComboBox {
        id: comboBoxMap
        y: 55
        x: parent.width - comboBoxMap.implicitWidth - 210
        z: 2

        model: [
            "Google Street Map", "Google Satellite", "Google Terrain", "Google Hybrid", "Google Labels",
            "Bing Road",  "Bing Satellite", "Bing Hybrid", "VWorld Street Map", "VWorld Satellite Map",
            "Japan-GSI Contour", "LINZ Basemap"
        ]
        implicitWidth: 200
        implicitHeight: 30

        style: ComboBoxStyle {
            background: Rectangle {
                id: rectCategory
                color: "#888888"
                implicitWidth: 200
                implicitHeight: 30
            }
            label: Text {
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                font.pointSize: 12
                font.family: "Courier"
                font.capitalization: Font.SmallCaps
                color: "white"
                text: comboBoxMap.currentText
            }
            //Настройка выпадающего меню
            property Component __dropDownStyle: MenuStyle {
                id: styleData
                frame: Rectangle {
                    //background
                    color: "green"
                    border.width: 1
                    border.color: "white"
                }
                padding.top: 12
                padding.bottom: 12
                itemDelegate.label: Text {
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignHCenter
                    font.pointSize: 12
                    font.family: "Courier"
                    font.capitalization: Font.SmallCaps
                    color: "white"
                    text: styleData.text
                }
            }
        }

        onActivated: {
            mainWindow.signalMapFullNameChanged(comboBoxMap.model[comboBoxMap.currentIndex])
            loader.active = false;
            loader.sourceComponent = flightView
            loader.active = true;
        }
    }

    QUAVPalette {  id: quavPal; colorGroupEnabled: true}

    /// @return true: View switches are not currently allowed
    function preventViewSwitch() { return m_rgPreventViewSwitch[m_rgPreventViewSwitch.length-1] }

    function showTool(toolTitle, toolSource, toolIcon) {
        toolDrawer.backIcon   = flightView.visible ? "/qmlimages/PaperPlane.svg" : "/qmlimages/Plan.svg"
        toolDrawer.toolTitle  = toolTitle
        toolDrawer.toolSource = toolSource
        toolDrawer.toolIcon   = toolIcon
        toolDrawer.visible    = true
    }

    function showAnylyzeTool() { showTool(qsTr("Analyze Tools"), "AnalyzeView.qml", "/qmlimages/Analyze.svg") }
    function showSetupTool() { showTool(qsTr("Vehicle Setup"), "SetupView.qml", "/qmlimages/Gears.svg") }
    function showSettingsTool() { showTool(qsTr("Application Settings"), "AppSettings.qml", "/res/QGCLogoWhite") }

    //-- Global simple message dialog
    function showMessageDialog(
        dialogTitle, dialogText, buttons = StandardButton.Yes | StandardButton.Cancel, acceptFunction = null
    ) {
        simpleMessageDialogComponent.createObject(
            mainWindow, { title: dialogTitle, text: dialogText, buttons: buttons, acceptFunction: acceptFunction}
        ).open()
    }

    // This variant is only meant to be called by QGCApplication
    function m_showMessageDialog(dialogTitle, dialogText) {
        showMessageDialog(dialogTitle, dialogText)
    }

    Component {
        id: simpleMessageDialogComponent
        QUAVSimpleMessageDialog {}
    }

    property bool m_forceClose: false

    function finishCloseProcess() {
        m_forceClose = true
        mainWindow.close()
    }

    property string closeDialogTitle: qsTr("Close %1").arg(QUAVControl.appName)

    function checkForUnsavedMission         () { checkForPendingParameterWrites() }

    function checkForPendingParameterWrites () {
        for (var index=0; index < QUAVControl.multiVehicleManager.vehicles.count; index++) {
            if (QUAVControl.multiVehicleManager.vehicles.get(index).parameterManager.pendingWrites) {
                mainWindow.showMessageDialog(
                    closeDialogTitle,
                    qsTr("You have pending parameter updates to a vehicle. If you close you will lose changes. Are you sure you want to close?"),
                    StandardButton.Yes | StandardButton.No,
                    function () {checkForActiveConnections()}
                )
                return;
            }
        }
        checkForActiveConnections()
    }

    function checkForActiveConnections ()
    {
        if (QUAVControl.multiVehicleManager.activeVehicle) {
            mainWindow.showMessageDialog(
                closeDialogTitle,
                qsTr("There are still active connections to vehicles. Are you sure you want to exit?"),
                StandardButton.Yes | StandardButton.No,
                function() {finishCloseProcess() }
            )
        } else {
            finishCloseProcess()
        }
    }

    onClosing: {
        if (!m_forceClose) {
            close.accepted = false
            checkForUnsavedMission()
        }
    }

    Loader {
        id: loader
        anchors.top: toolbar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        sourceComponent: flightView
    }

    MainToolBar {
        id:         toolbar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height:     ScreenTools.toolbarHeight
        visible:    !(QUAVControl.videoManager.fullScreen && flightView.visible)
    }

    function showToolSelectDialog() {
        if (!mainWindow.preventViewSwitch()) {toolSelectDialogComponent.createObject(mainWindow).open() }
    }

    Component {
        id: toolSelectDialogComponent

        QUAVPopupDialog {
            id: toolSelectDialog
            title: qsTr("Select Tool")
            buttons: StandardButton.Close

            property real m_toolButtonHeight: ScreenTools.defaultFontPixelHeight*3
            property real m_margins:          ScreenTools.defaultFontPixelWidth

            ColumnLayout {
                id: innerLayout
                Layout.margins: toolSelectDialog.m_margins
                spacing:        ScreenTools.defaultFontPixelWidth

                SubMenuButton {
                    id:               setupButton
                    height:           toolSelectDialog.m_toolButtonHeight
                    Layout.fillWidth: true
                    text:             qsTr("Vehicle Setup")
                    imageColor: "transparent"
                    imageResource:    "/qmlimages/Gears.svg"
                    onClicked: {
                        if (!mainWindow.preventViewSwitch()) {
                            toolSelectDialog.close()
                            mainWindow.showSetupTool()
                        }
                    }
                }

                SubMenuButton {
                    id:                  analyzeButton
                    height:             toolSelectDialog.m_toolButtonHeight
                    Layout.fillWidth:   true
                    text:               qsTr("Analyze Tools")
                    imageResource:      "/qmlimages/Analyze.svg"
                    imageColor:         "transparent"
                    visible:             QUAVControl.corePlugin.showAdvancedUI
                    onClicked : {
                        if (!mainWindow.preventViewSwitch()) {
                            toolSelectDialog.close()
                            mainWindow.showAnylyzeTool()
                        }
                    }
                }

                SubMenuButton {
                    id: settingsButton
                    height: toolSelectDialog.m_toolButtonHeight
                    Layout.fillWidth: true
                    text: qsTr("Application Settings")
                    imageResource: "/res/QGCLogoFull"
                    imageColor: "transparent"
                    visible: !QUAVControl.corePlugin.options.combineSettingsAndSetup
                    onClicked: {
                        if (!mainWindow.preventViewSwitch()) {
                            toolSelectDialog.close()
                            mainWindow.showSettingsTool()
                        }
                    }
                }
            }
        }
    }

    Component {
        id:             flightView
        FlyView {
            anchors.fill:   parent
        }
    }

    Drawer {
        id: toolDrawer
        width: mainWindow.width
        height: mainWindow.height
        edge:   Qt.LeftEdge
        dragMargin: 0
        closePolicy: Drawer.NoAutoClose
        interactive: false
        visible: false

        property alias backIcon:   backIcon.source
        property alias toolTitle:  toolbarDrawerText.text
        property alias toolSource: toolDrawerLoader.source
        property alias toolIcon:   toolIcon.source

        // Unload the loader only after closed, otherwise we will see a "blank" loader in the meantime
        onClosed: { toolDrawer.toolSource = "" }

        Rectangle {
            id:            toolDrawerToolbar
            anchors.left:  parent.left
            anchors.right: parent.right
            anchors.top:   parent.top
            height:        ScreenTools.toolbarHeight
            color:         quavPal.toolbarBackground

            RowLayout {
                anchors.leftMargin: ScreenTools.defaultFontPixelWidth
                anchors.left:       parent.left
                anchors.top:        parent.top
                anchors.bottom:     parent.bottom
                spacing:            ScreenTools.defaultFontPixelWidth

                QUAVColoredImage {
                    id: backIcon
                    width: ScreenTools.defaultFontPixelHeight*2
                    height: ScreenTools.defaultFontPixelHeight*2
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    color: quavPal.text
                }

                QUAVLabel {
                    id: backTextLabel
                    text: qsTr("Back")
                }

                QUAVLabel {
                    font.pointSize: ScreenTools.largeFontPointSize
                    text:           "<"
                }

                QUAVColoredImage {
                    id: toolIcon
                    width: ScreenTools.defaultFontPixelHeight*2
                    height: ScreenTools.defaultFontPixelHeight*2
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    color: quavPal.text
                }

                QUAVLabel {
                    id:             toolbarDrawerText
                    font.pointSize: ScreenTools.largeFontPointSize
                }
            }

            QUAVMouseArea {
                anchors.top:    parent.top
                anchors.bottom: parent.bottom
                x:              parent.mapFromItem(backIcon, backIcon.x, backIcon.y).x
                width:          (backTextLabel.x + backTextLabel.width) - backIcon.x
                onClicked:      { toolDrawer.visible = false}
            }
        }

        Loader {
            id: toolDrawerLoader
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: toolDrawerToolbar.bottom
            anchors.bottom: parent.bottom
        }
    }

    // We have to create the popup windows for the Analyze pages here so that the creation context is rooted
    // to mainWindow. Otherwise if they are rooted to the AnalyzeView itself they will die when the analyze viewSwitch
    // closes.

    function createrWindowedAnalyzePage(title, source) {
        var windowedPage = windowesAnalyzePage.createObject(mainWindow)
        windowedPage.title = title
        windowedPage.source = source
    }

    Component {
        id: windowesAnalyzePage

        Window {
            width: ScreenTools.defaultFontPixelWidth * 100
            height: ScreenTools.defaultFontPixelHeight * 40
            visible: true

            property alias source: loader.source

            Rectangle {
                color: QUAVControl.globalPalette.window
                anchors.fill: parent

                Loader {
                    id: loader
                    anchors.fill: parent
                    onLoaded: item.popped = true
                }
            }

            onClosing: {
                visible = false
                source = ""
            }
        }
    }
}
