import QtQuick 2.3
import QtQuick.Window 2.2
import QtQuick.Controls 1.2

import QtGraphicalEffects 1.0

import QtMultimedia             5.4

import QUAVControl.FlightDisplay 1.0
import QUAVControl.FlightMap     1.0
import QUAVControl               1.0

Item {
    id:    m_itemVideo

    PhotoCaptureControls {
        id: stillControls
        y: 7
        x: parent.width - 205
        z: 2

        width: 200
        height: 30
        camera: camera
        visible: globals.cameraAct
    }

    Component.onCompleted: {
        camera.captureMode = Camera.CaptureStillImage
        camera.start()
    }

    Camera {
        id: camera
        captureMode: Camera.CaptureVideo

        videoRecorder {
            resolution: mainWindow.cameraResolution
            frameRate: 30
        }
    }

    Rectangle {
        id: rectVideo
        x: 0
        y: globals.videoOnWindow? 0 : mainWindow.height - 300

        width: globals.videoOnWindow? mainWindow.width : 400
        height: globals.videoOnWindow? mainWindow.height : 300
        color: "grey"

        VideoOutput {
            id: videoOutput
            anchors.fill: rectVideo
            anchors.centerIn: rectVideo
            fillMode: VideoOutput.PreserveAspectCrop

            source: camera

            ProximityRadarVideoView {
                anchors.fill: videoOutput
                visible: globals.videoOnWindow
            }
        }

        MouseArea
        {
            anchors.fill: rectVideo
            onClicked: {globals.videoOnWindow = !globals.videoOnWindow}
        }
    }
}
