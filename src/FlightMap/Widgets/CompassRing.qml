import QtQuick            2.3
import QtLocation         5.3
import QtPositioning      5.3
import QtGraphicalEffects 1.0

import QUAVControl             1.0
import QUAVControl.Controls    1.0
import QUAVControl.ScreenTools 1.0

Item {
    id: m_root
    property var vehicle: QUAVControl.multiVehicleManager.activeVehicle

    property real m_defaultSize: ScreenTools.defaultFontPixelHeight*45

    property real m_heading:    vehicle ? vehicle.heading.rawValue : 0
    property real m_pitch:      vehicle ? vehicle.pitch.rawValue : 0

    property real fixPitchTranspBlueUp   : 90.00;
    property real fixPitchTranspBlueLow  : 67.25;

    property real fixPitchBlueUp         : 67.25;
    property real fixPitchBlueLow        : 0;

    property real fixPitchGreenUp        : 0;
    property real fixPitchGreenLow       : -67.25;

    property real fixPitchGreenTranspUp  : -67.25;
    property real fixPitchGreenTranspLow : -90.00;

    property real coeffUp           : 0.0
    property real coeffLow          : 0.0

    property string colorFull       : ""
    property string colorUp         : ""
    property string colorLow        : ""

    property real fullDimPitch      : 22.25
    property real delta             : 0.0000001

    property var ctx

    property real radius:       0.0

    property real  xIn: 0.0;
    property real  yIn: 0.0;
    property real  xFn: 0.0;
    property real  yFn: 0.0;

    property real fixPitchUp: 0.0;
    property real fixPitchLow: 0.0;

    function defMainCompassParams()
    {
        fixPitchUp  = m_pitch + fullDimPitch;
        fixPitchLow = m_pitch - fullDimPitch;

        if (fixPitchUp > fixPitchTranspBlueUp)
        {
            coeffUp         = 0.5
            coeffLow        = 0.5

            colorUp         = "transparent"
            colorLow        = "blue"
        }
        else if (fixPitchLow < fixPitchGreenTranspLow)
        {
            coeffUp         = 0.5
            coeffLow        = 0.5

            colorUp         = "green"
            colorLow        = "transparent"
        }
        else if (
            (fixPitchUp  < fixPitchTranspBlueUp && fixPitchUp >= fixPitchTranspBlueLow) &&
            (fixPitchLow <= fixPitchBlueUp      && fixPitchLow >= fixPitchBlueLow)
        )
        {
            coeffUp  = 0.5*(fixPitchUp - fixPitchTranspBlueLow)/fullDimPitch
            coeffLow = 0.5*(fixPitchBlueUp-fixPitchLow)/fullDimPitch

            colorUp         = "transparent"
            colorLow        = "blue"
        }
        else if (
            (fixPitchUp <= fixPitchBlueUp      && fixPitchLow >= fixPitchBlueLow)
        )
        {
            colorFull = "blue"
        }
        else if (
            (fixPitchUp  < fixPitchBlueUp   && fixPitchUp >= fixPitchBlueLow) &&
            (fixPitchLow <= fixPitchGreenUp && fixPitchLow >= fixPitchGreenLow)
        )
        {
            coeffUp  = 0.5*(fixPitchUp - fixPitchBlueLow)/fullDimPitch
            coeffLow = 0.5*(fixPitchGreenUp-fixPitchLow)/fullDimPitch

            colorUp         = "blue"
            colorLow        = "green"
        }
        else if (
            (fixPitchUp <= fixPitchGreenUp  && fixPitchLow >= fixPitchGreenLow)
        )
        {
            colorFull = "green"
        }
        else if (
            (fixPitchUp  < fixPitchGreenUp       && fixPitchUp >= fixPitchGreenLow) &&
            (fixPitchLow < fixPitchGreenTranspUp && fixPitchLow >= fixPitchGreenTranspLow)
        )
        {
            coeffUp  = 0.5*(fixPitchUp - fixPitchGreenLow)/fullDimPitch
            coeffLow = 0.5*(fixPitchGreenTranspUp-fixPitchLow)/fullDimPitch

            colorUp         = "green"
            colorLow        = "transparent"
        }
    }

    function outputLine(lineColor, lineWidth, inX, inY, fnX, fnY) {
        ctx.beginPath();
        ctx.strokeStyle = lineColor;
        ctx.lineWidth = lineWidth;
        ctx.moveTo(inX, inY);
        ctx.lineTo(fnX, fnY)
        ctx.stroke();
    }

    function outputFullCircle(radius)
    {
        ctx.beginPath();
        ctx.fillStyle = colorFull;
        ctx.arc(0, 0, radius, -Math.PI/2 , -Math.PI/2 + 2*Math.PI, false)
        ctx.fill();
    }

    function outputSegmentCircle(radius, alfIn, alfFn, color)
    {
        ctx.beginPath();
        ctx.fillStyle = color;
        ctx.arc(0, 0, radius, alfIn, alfFn, false)
        ctx.moveTo(radius*Math.cos(alfIn), -1.0*radius*Math.sin(alfIn));
        ctx.lineTo(radius*Math.cos(alfFn), -1.0*radius*Math.sin(alfFn));
        ctx.fill();
    }

    function createSegmentCircle(radius, alfIn, alfFn, coeffHor, color)
    {
        var h = 0.0;
        var deltaAlfFix = 0.0;
        if (Math.abs(coeffHor-0.5) > delta)
        {
            if (coeffHor-0.5 < 0.0) h = 2*radius*Math.abs(coeffHor);
            else                    h = 2*radius*Math.abs(1-coeffHor);

            deltaAlfFix = (Math.PI - 2*Math.acos(1-h/radius))/2.0

            if (coeffHor-0.5 < 0.0)  outputSegmentCircle(radius, alfIn+deltaAlfFix, alfFn-deltaAlfFix, color)
            else                     outputSegmentCircle(radius, alfIn-deltaAlfFix, alfFn+deltaAlfFix, color)
        }
        else  outputSegmentCircle(radius, alfIn, alfFn, color)
    }

    function outputPitchAngleScale()
    {
        var normX1 = yIn - yFn
        var normY1 = xFn - xIn

        var normX2 = yFn - yIn
        var normY2 = xIn - xFn

        var normL1 = Math.sqrt(normX1*normX1+normY1*normY1)
        normX1 = (normX1*50.0)/normL1
        normY1 = (normY1*50.0)/normL1

        var normL2 = Math.sqrt(normX2*normX2+normY2*normY2)
        normX2 = (normX2*50.0)/normL2
        normY2 = (normY2*50.0)/normL2

        for (var i = 9; i >= 0; i--)
            outputLine(Qt.rgba(1, 1, 1, 1), 2, (xIn * i/10)+normX1, (yIn * i/10)+normY1, (xIn * i/10)+normX2, (yIn * i/10)+normY2)


        for (var i = 1; i <= 9; i++)
            outputLine(Qt.rgba(1, 1, 1, 1), 2, (xFn * i/10)+normX1, (yFn * i/10)+normY1, (xFn * i/10)+normX2, (yFn * i/10)+normY2)
    }

    CompassRingValues {
        id:                     compassRingValues
        vehicle:                m_root.vehicle
    }

    Item {
        id: instrument
        anchors.fill: parent

        Image {
            id:                   pointer
            source:               "/qmlimages/attitudePointer.svg"
            mipmap:               true
            fillMode:             Image.PreserveAspectFit
            anchors.leftMargin:   m_pointerMargin
            anchors.rightMargin:  m_pointerMargin
            anchors.topMargin:    m_pointerMargin
            anchors.bottomMargin: m_pointerMargin
            anchors.fill:         parent

            transform: Rotation {
                origin.x: pointer.width /2
                origin.y: pointer.height /2
                angle: m_heading
            }

            readonly property real m_pointerMargin: 30
        }

        Image {
            source: "/qmlimages/compassInstrumentDial.svg"
            mipmap: true
            fillMode: Image.PreserveAspectFit
            anchors.centerIn: instrument
            sourceSize.height: m_defaultSize
            sourceSize.width:  m_defaultSize
        }
    }

    Canvas {
        id: compassCanvas
        anchors.fill:     m_root
        opacity:          0.5

        onPaint: {
            if (compassRingValues.telemetryAvailable)
            {
                radius    = (m_defaultSize-ScreenTools.defaultFontPixelHeight)/2
                var fixRadius = 8

                colorFull = ""
                colorUp   = ""
                colorLow  = ""

                coeffUp  = 0.0
                coeffLow = 0.0

                fixPitchUp  = 0.0
                fixPitchLow = 0.0

                defMainCompassParams();

                ctx = getContext("2d")
                ctx.reset();
                ctx.translate(30+pointer.width /2, 30+pointer.height /2)

                if (colorFull != "")
                {
                    outputFullCircle(radius, colorFull)

                    xIn = 1.0*radius*Math.cos(m_heading*Math.PI/180.0);
                    yIn = 1.0*radius*Math.sin(m_heading*Math.PI/180.0);

                    xFn = -1.0*radius*Math.cos(m_heading*Math.PI/180.0);
                    yFn = -1.0*radius*Math.sin(m_heading*Math.PI/180.0);

                    outputPitchAngleScale()
                }

                if (colorUp != "" && colorLow != "")
                {
                    createSegmentCircle(radius, -Math.PI/2 + m_heading*Math.PI/180.0,  Math.PI/2 + m_heading*Math.PI/180.0, coeffUp,  colorUp)
                    createSegmentCircle(radius,  Math.PI/2 + m_heading*Math.PI/180.0, 3*Math.PI/2 + m_heading*Math.PI/180.0, coeffLow, colorLow)

                    xIn =      radius*Math.sin(Math.PI/2 + m_heading*Math.PI/180.0);
                    yIn = -1.0*radius*Math.cos(Math.PI/2 + m_heading*Math.PI/180.0);

                    xFn =      radius*Math.sin(3*Math.PI/2 + m_heading*Math.PI/180.0);
                    yFn = -1.0*radius*Math.cos(3*Math.PI/2 + m_heading*Math.PI/180.0);

                    outputPitchAngleScale()
                }

                ctx.beginPath();
                ctx.fillStyle = "white";
                ctx.arc(0.0, 0.0, fixRadius, -Math.PI/2 , -Math.PI/2 + 2*Math.PI, false)
                ctx.fill();
            }
        }

        Timer {
            interval: 100;
            running:  true;
            repeat:   true;
            onTriggered: { compassCanvas.requestPaint() }
        }
    }

    Rectangle {
        id: mask
        anchors.fill: instrument
        anchors.centerIn: instrument
        radius: width/2
        color: "transparent"
    }

    OpacityMask {
        anchors.fill: instrument
        source: instrument
        maskSource: mask
    }

    Item {
        anchors.fill: parent
        visible: compassRingValues.telemetryAvailable

        QUAVLabel{
            x:                      10
            y:                      50
            text:                   "heading " + m_heading.toFixed(3).toString()
            font.family:            ScreenTools.demiboldFontFamily
            color:                  "red"
        }

        QUAVLabel{
            x:                      10
            y:                      90
            text:                   "pitch " + m_pitch.toFixed(3).toString()
            font.family:            ScreenTools.demiboldFontFamily
            color:                  "red"
        }
    }

    // Верхняя шкала по pitch
    Item {
        anchors.fill: parent
        visible: compassRingValues.telemetryAvailable

        Repeater {
            model: 10

            Text {
                x:       (30+pointer.width /2)   + xIn * (9-index)/10
                y:       ( 30+pointer.height /2) + yIn * (9-index)/10
                text:     ((fixPitchUp - fullDimPitch*(index)/9.00).toFixed(3)).toString()
                font {
                    family:    "Helvetica"
                    pointSize: 9
                    italic:    true
                }
                color: "black"
                transform: Rotation {
                    angle: m_heading+90
                }
            }
        }
    }

    // Нижняя шкала по pitch
    Item {
        anchors.fill: parent
        visible: compassRingValues.telemetryAvailable

        Repeater {
            model: 9

            Text {
                x:       (30+pointer.width /2)  + xFn * (index+1)/10
                y:       (30+pointer.height /2) + yFn * (index+1)/10
                text:     ((fixPitchLow + fullDimPitch*(8-index)/8.00)).toFixed(3).toString()
                font {
                    family:    "Helvetica"
                    pointSize: 10
                    italic:    true
                }
                color: "black"
                transform: Rotation {
                    angle: m_heading+90
                }
            }
        }
    }
}
