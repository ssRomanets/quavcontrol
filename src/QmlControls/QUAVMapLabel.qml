import QtQuick          2.3
import QtQuick.Controls 1.2

import QUAVControl.Controls  1.0
import QUAVControl.Palette   1.0

/// Text control used for displaying text of Maps
QUAVLabel {
    property var map

    QUAVMapPalette {id: mapPal; lightColors: map.isSatelliteMap}

    color: mapPal.text
    style: Text.Outline
    styleColor: mapPal.textOutline
}
