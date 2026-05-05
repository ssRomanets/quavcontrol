import QtQuick          2.11
import QtQuick.Controls 2.4
import QtQuick.Dialogs  1.3
import QtQuick.Layouts  1.11



import QUAVControl.ScreenTools 1.0
import QUAVControl.FlightDisplay 1.0

Item {
    id: itemVideo

//

//    Component.onCompleted: {
//        camera.captureMode = Camera.CaptureStillImage
//        camera.start()
//    }

//    Camera {
//        id: camera
//        captureMode: Camera.CaptureVideo

//        videoRecorder {
//            resolution: cameraResolution
//            frameRate: 30
//        }
//    }

//    VideoOutput {
//        id: viewfinder
//        visible: true

//        x: 0
//        y: globals.videoAct? 20 : mainWindow.height - 342

//        width: globals.videoAct? mainWindow.width : 450
//        height: globals.videoAct? mainWindow.height : 450

//        source: camera
//        autoOrientation: false

//        Rectangle {
//            id: rectCompassVideoId;

//            color: "transparent"
//            width: 2*viewfinder.width / 3
//            height: 2*viewfinder.height / 3;
//            anchors.centerIn: viewfinder;

//            FlyViewInstrumentalPanel
//            {
//                id:                instrumentPanel
//                anchors.centerIn:  rectCompassVideoId
//                width:             m_rightPanelWidth
//                visible:           globals.videoAct
//            }
//        }

//        MouseArea
//        {
//            anchors.fill: viewfinder
//            onClicked: {globals.videoAct = !globals.videoAct}
//        }
//    }
}
