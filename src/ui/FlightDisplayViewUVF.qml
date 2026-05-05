import QtQuick 2.3
import QtQuick.Window 2.2
import QtQuick.Controls 1.2
import QtQuick.Dialogs          1.3
import QtQuick.Layouts          1.11

import QtGraphicalEffects 1.0

import QtMultimedia             5.4

import QUAVControl               1.0
import QUAVControl.Controls      1.0
import QUAVControl.FlightDisplay 1.0
import QUAVControl.FlightMap     1.0
import QUAVControl.ScreenTools 1.0

Item {
    id:    m_itemVideo

    readonly property real m_minWidth: ScreenTools.defaultFontPixelWidth*20
    readonly property real m_maxWidth: ScreenTools.defaultFontPixelWidth*30

    QUAVButton {
        id: btnSelectVideoFile
        y: 7
        x: parent.width - btnSelectVideoFile.implicitWidth - 750
        z: 2
        visible: !globals.cameraAct
        text: qsTr("Select video file")
        onClicked: openVideoFile.open()
        Layout.minimumWidth: m_minWidth
        Layout.maximumWidth: m_maxWidth
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter

        FileDialog {
            id: openVideoFile
            title: qsTr("Select video file")
            folder: shortcuts.home
            nameFilters: [qsTr("Avi file (*.avi)")]
            defaultSuffix: "avi"
            selectExisting: true
            onAccepted: {
                if (mediaPlayer.playing()) mediaPlayer.stop()
                globals.videoFileName = openVideoFile.fileUrl

                mediaPlayer.play()
                close()
            }
        }
    }

    Rectangle {
        id: rectVideo

        x: 0
        y: globals.videoOnWindow? 0 : mainWindow.height - 300

        width: globals.videoOnWindow? mainWindow.width : 400
        height: globals.videoOnWindow? mainWindow.height : 300
        color: "black"

        MediaPlayer {
            id: mediaPlayer
            source: globals.videoFileName
            loops: MediaPlayer.Infinite
        }

        VideoOutput {
            id: videoOutput
            anchors.fill: rectVideo
            anchors.centerIn: rectVideo
            fillMode: VideoOutput.PreserveAspectCrop
            source: mediaPlayer

            ProximityRadarVideoView {
                anchors.fill: videoOutput
                visible: globals.videoOnWindow
            }

            Component.onCompleted: {  if (globals.videoFileName !== "") mediaPlayer.play() }
        }

        MouseArea
        {
            anchors.fill: rectVideo
            onClicked: {globals.videoOnWindow = !globals.videoOnWindow}
        }
    }
}
