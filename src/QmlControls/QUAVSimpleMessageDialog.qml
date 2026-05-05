import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs  1.3

import QUAVControl.Controls 1.0
import QUAVControl.ScreenTools 1.0

QUAVPopupDialog {
    property alias         text: label.text
    property var acceptFunction: null
    buttons:    null

    onAccepted: { if (acceptFunction){ acceptFunction() } }

    onRejected: { if (acceptFunction){ acceptFunction() } }

    ColumnLayout {
        QUAVLabel {
            id:                  label
            Layout.maximumWidth: mainWindow.width / (ScreenTools.isMobile ? 2 : 3)
            wrapMode:            Text.WordWrap
        }
    }
}
