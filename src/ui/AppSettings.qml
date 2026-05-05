import QtQuick          2.3
import QtQuick.Controls 1.2
import QtQuick.Layouts  1.2

import QUAVControl             1.0
import QUAVControl.Palette     1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

Rectangle {
    id: settingsView
    color: quavPal.window
    z: QUAVControl.zOrderTopMost

    QUAVPalette {id: quavPal}
}
