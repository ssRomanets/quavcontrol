pragma Singleton

import QtQuick          2.12
import QtQuick.Controls 1.2
import QtQuick.Window   2.2

import QUAVControl                       1.0
import QUAVControl.ScreenToolsController 1.0

Item {
    id: m_screenTools

    //-- The point and pixel font size values are computed at runtime
    property real defaultFontPointSize: 10
    property real platformFontPointSize: 10

    /// You can use this property to position ui elements in a screen resolution independent manner. Using fixed positioning values should not
    /// be done. All positioning should be done using anchors or a ratio of the defaultFontPixelHeight and defaultFontPixelWidth values. This way
    /// your ui elements will reposition themselves appropriately on varying screen sizes and resolutions.
    property real defaultFontPixelHeight:    10

    /// You can use this property to position ui elements in a screen resolution independent manner. Using fixed positioning values should not
    /// be done. All positioning should be done using anchors or a ratio of the defaultFontPixelHeight and defaultFontPixelWidth values. This way
    /// your ui elements will reposition themselves appropriately on varying screen sizes and resolutions.
    property real defaultFontPixelWidth:    10

    property real mediumFontPointSize:       10
    property real largeFontPointSize:       10

    property real toolbarHeight:            0

    readonly property real mediumFontPointRatio: 1.25
    readonly property real largeFontPointRatio:  1.5

    property real realPixelDensity: {
        //-- If a plugin defines it, just use what it tells us
        if (QUAVControl.corePlugin.options.devicePixelDensity != 0) {
            return QUAVControl.corePlugin.options.devicePixelDensity
        }
        //-- Android is rather unreliable
        if (isAndroid) {
            // Lets assume it's unlikely you have a tablet over 300mm wide
            if ((Screen.width / Screen.pixelDensity) > 300) { return Screen.pixelDensity * 2}
        }
        //-- Let's use what the system tells us
        return Screen.pixelDensity
    }

    property bool isAndroid:                        ScreenToolsController.isAndroid
    property bool isiOS:                            ScreenToolsController.isiOS
    property bool isMobile:                         ScreenToolsController.isMobile
    property bool isTinyScreen:                     (Screen.width / realPixelDensity) < 120
    property bool isShortScreen:                     ((Screen.height /realPixelDensity) < 120) ||(ScreenToolsController.isMobile && ((Screen.height / Screen.width) < 0.6))

    readonly property real minTouchMillimeters:     10
    property real minTouchPixels:                   0

    // The implicit heights/widths for our custom control set
    property real implicitButtonWidth: Math.round(defaultFontPixelWidth  * (isMobile ? 7.0 : 5.0))
    property real implicitButtonHeight: Math.round(defaultFontPixelHeight * (isMobile ? 2.0 : 1.6))

    property real implicitComboBoxHeight: Math.round(defaultFontPixelHeight * (isMobile ? 2.0 : 1.6))
    property real implicitComboBoxWidth:  Math.round(defaultFontPixelWidth * (isMobile ? 7.0 : 5.0))
    property real comboBoxPadding:        defaultFontPixelWidth

    // It's not possible to centralize an even number of pixels, checkBoxIndicatorSize should be an odd number to allow centralization
    property real checkBoxIndicatorSize: 2*Math.floor(defaultFontPixelHeight*(isMobile ? 1.5 : 1.0) / 2) + 1



    readonly property string normalFontFamily:      ScreenToolsController.normalFontFamily
    readonly property string demiboldFontFamily:    ScreenToolsController.boldFontFamily

    onRealPixelDensityChanged: { m_setBasePointSize(defaultFontPointSize) }

    /// \private
    function m_setBasePointSize(pointSize) {
        m_textMeasure.font.pointSize = pointSize
        defaultFontPointSize          = pointSize
        defaultFontPixelHeight       = Math.round(m_textMeasure.fontHeight/2.0)*2
        defaultFontPixelWidth        = Math.round(m_textMeasure.fontWidth/2.0)*2

        mediumFontPointSize          = defaultFontPointSize*m_screenTools.mediumFontPointRatio

        largeFontPointSize           = defaultFontPointSize*m_screenTools.largeFontPointRatio
        minTouchPixels               = Math.round(minTouchMillimeters * realPixelDensity)
        if (minTouchPixels / Screen.height > 0.15) {
            // If using physical sizing takes up too much of the vertical real estate fall back to font based sizing
            minTouchPixels           = defaultFontPixelHeight*3
        }
        toolbarHeight                = isMobile ? minTouchPixels : defaultFontPixelHeight*3
        toolbarHeight                = toolbarHeight*QUAVControl.corePlugin.options.toolbarHeightMultiplier
    }

    Text {
        id:   m_defaultFont
        text: "X"
    }

    Text {
        id:   m_textMeasure
        text: "X"
        font.family: normalFontFamily
        property real fontWidth: contentWidth
        property real fontHeight: contentHeight
        Component.onCompleted: {
            //-- First, compute platform, default size
            if (ScreenToolsController.isMobile) {
                //-- Check iOS really tiny screens (iPhone 4s/5/5s)
                if (ScreenToolsController.isiOS) {
                    if (ScreenToolsController.isiOS && Screen.width < 570) {
                        // For iPhone 4s size we don't fit with additional tweaks to fit screen,
                        // we will just drop point size to make things fit. Correct size not yet determined.
                        platformFontPointSize = 12;
                    } else {
                        platformFontPointSize = 14;
                    }
                } else if ((Screen.width / readPixelDensity) < 120) {
                    platformFontPointSize = 11;
                    // Other Android
                } else {
                    platformFontPointSize = 14;
                }
            } else {
                platformFontPointSize = m_defaultFont.font.pointSize;
            }
            //-- See if we are using a custom size
            var m_appFontPointSizeFact = QUAVControl.settingsManager.appSettings.appFontPointSize
            var baseSize = m_appFontPointSizeFact.value
            console.log("m_appFontPointSizeFact.value " + m_appFontPointSizeFact.value)
            //-- Sanity check
            if (baseSize < m_appFontPointSizeFact.min || baseSize > m_appFontPointSizeFact.max) {
                baseSize = platformFontPointSize
                m_appFontPointSizeFact.value = baseSize
            }

            //-- Set size saved in settings
            m_screenTools.m_setBasePointSize(baseSize)
        }
    }
}














