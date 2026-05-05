import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs  1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

AnalyzePage {
    id:              logDownloadPage
    pageComponent:   pageComponent
    pageDescription: qsTr("Log Download allows you to download binary log files from your vehicle. Click Refresh to get list of available logs.")

    Component {
        id: pageComponent

        RowLayout {
            width:  availableWidth
            height: availableHeight

        }
    }
}
