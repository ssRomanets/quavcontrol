import QtQuick 2.12

// Used to manage state for itesm using with QUAVPipOveral
Item {
    id:     m_root
    state:  initState

    readonly property string initState:             "init"
    readonly property string fullState:             "full"

    property var  pipOverlay            // QGCPipOverlay control

    property var m_clientControl: m_root.parent

//    states: [
//        State {
//            name: fullState
//            AnchorChanges {
//                target:         m_clientControl
//                anchors.top:    pipOverlay.parent.top
//                anchors.bottom: pipOverlay.parent.bottom
//                anchors.left:   pipOverlay.parent.left
//                anchors.right:  pipOverlay.parent.right
//            }
//        }
//    ]
}
