import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs  1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

AnalyzePage {
    id:              mavlinkConsolePage
    pageComponent:   pageComponent
    pageDescription: qsTr("Provides a connection to the vehicle's system shell.")
    allowPopout:     true

    Component {
        id: pageComponent

        ColumnLayout {
            id: consoleColumn
            height: availableHeight
            width: availableWidth
        }
    }
}


