import QtQuick                 2.3
import QtQuick.Controls        1.2
import QtQuick.Controls.Styles 1.4
import QtQuick.Dialogs         1.2
import QtLocation              5.3
import QtPositioning           5.3
import QtQuick.Layouts         1.2

import QUAVControl             1.0
import QUAVControl.ScreenTools 1.0
import QUAVControl.Controls    1.0
import QUAVControl.Palette     1.0
import QUAVControl.FlightMap   1.0

Loader {
    width: parent.width
    source: QUAVControl.settingsManager.flyViewSettings.alternateInstrumentPanel.rawValue ?
                "qrc:/qml/QUAVInstrumentWidgetAlternate.qml" : "qrc:/qml/QUAVInstrumentWidget.qml"
}
