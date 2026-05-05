import QtQuick 2.3

import QUAVControl.Palette     1.0
import QUAVControl.ScreenTools 1.0

/// QUAV version of Flickable control that shows horizontal/vertial scroll indicators
Flickable {
    id:                   root
    boundsBehavior:       Flickable.StopAtBounds
    clip:                 true
    maximumFlickVelocity: (ScreenTools.realPixelDensity * 25.4) * 8
}
