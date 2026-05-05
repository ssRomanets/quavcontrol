import QtQuick 2.12

/// Object which exposes vehicle distanceSensors FactGroup information for use in UI
QtObject {
    property var  vehicle
    property bool telemetryAvailable: vehicle && vehicle.distanceSensors.telemetryAvailable

    property real rotationNoneValue:   m_distanceSensors ? m_distanceSensors.rotationNone.value   : NaN
    property real rotationYaw45Value:  m_distanceSensors ? m_distanceSensors.rotationYaw45.value  : NaN
    property real rotationYaw90Value:  m_distanceSensors ? m_distanceSensors.rotationYaw90.value  : NaN
    property real rotationYaw135Value: m_distanceSensors ? m_distanceSensors.rotationYaw135.value : NaN
    property real rotationYaw180Value: m_distanceSensors ? m_distanceSensors.rotationYaw180.value : NaN
    property real rotationYaw225Value: m_distanceSensors ? m_distanceSensors.rotationYaw225.value : NaN
    property real rotationYaw270Value: m_distanceSensors ? m_distanceSensors.rotationYaw270.value : NaN
    property real rotationYaw315Value: m_distanceSensors ? m_distanceSensors.rotationYaw315.value : NaN

    property string rotationNoneValueString:   m_distanceSensors ? m_distanceSensors.rotationNone.valueString   : m_noValueStr
    property string rotationYaw45ValueString:  m_distanceSensors ? m_distanceSensors.rotationYaw45.valueString  : m_noValueStr
    property string rotationYaw90ValueString:  m_distanceSensors ? m_distanceSensors.rotationYaw90.valueString  : m_noValueStr
    property string rotationYaw135ValueString: m_distanceSensors ? m_distanceSensors.rotationYaw135.valueString : m_noValueStr
    property string rotationYaw180ValueString: m_distanceSensors ? m_distanceSensors.rotationYaw180.valueString : m_noValueStr
    property string rotationYaw225ValueString: m_distanceSensors ? m_distanceSensors.rotationYaw225.valueString : m_noValueStr
    property string rotationYaw270ValueString: m_distanceSensors ? m_distanceSensors.rotationYaw270.valueString : m_noValueStr
    property string rotationYaw315ValueString: m_distanceSensors ? m_distanceSensors.rotationYaw315.valueString : m_noValueStr

    property var rgRotationValues: [
        rotationNoneValue,   rotationYaw45Value,  rotationYaw90Value,  rotationYaw135Value,
        rotationYaw180Value, rotationYaw225Value, rotationYaw270Value, rotationYaw315Value
    ]

    property var rgRotationValueStrings: [
        rotationNoneValueString,   rotationYaw45ValueString,  rotationYaw90ValueString,  rotationYaw135ValueString,
        rotationYaw180ValueString, rotationYaw225ValueString, rotationYaw270ValueString, rotationYaw315ValueString
    ]

    property var    m_distanceSensors: vehicle ? vehicle.distanceSensors : null
    property string m_noValueStr:            qsTr("--.--")
}













