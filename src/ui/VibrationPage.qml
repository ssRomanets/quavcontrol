import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs  1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

AnalyzePage {
    id:              vibrationPage
    pageComponent:   pageComponent
    pageDescription: qsTr("Analyze vibration associated with your vehicle.")
    allowPopout:     true

    Component {
        id: pageComponent

        Item {
            width: childrenRect.width
            height: childrenRect.height
        }
    }
}


