import QtQuick          2.12
import QtQuick.Controls 2.12

import QUAVControl.Palette       1.0
import QUAVControl.ScreenTools   1.0

Text {
    font.pointSize: ScreenTools.defaultFontPointSize
    font.family:    ScreenTools.normalFontFamily
    color:          quavPal.text
    antialiasing:   true

    QUAVPalette {id: quavPal; colorGroupEnabled: enabled}
}
