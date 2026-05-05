import QtQuick          2.3
import QtQuick.Controls 1.2

import QUAVControl 1.0
import QUAVControl.Palette 1.0
import QUAVControl.Controls 1.0
import QUAVControl.ScreenTools 1.0

/// Base view control for all Analyze pages
Item {
    anchors.fill: parent
    anchors.margins: ScreenTools.defaultFontPixelWidth

    property alias pageComponent:   pageLoader.sourceComponent
    property alias pageName:        pageNameLabel.text
    property alias pageDescription: pageDescriptionLabel.text
    property alias headerComponent: headerLoader.sourceComponent

    property real availableWidth:   width - pageLoader.x
    property real availableHeight:  height - mainContent.y
    property bool allowPopout:      false
    property bool popped:           false
    property real m_margins:        ScreenTools.defaultFontPixelHeight*0.5

    signal popout()

    QUAVPalette { id: quavPal; colorGroupEnabled: enabled }

    Loader {
        id: headerLoader
        anchors.topMargin:   m_margins
        anchors.top:         parent.top
        anchors.left:        parent.left
        anchors.rightMargin: m_margins
        anchors.right:       parent.right
        visible:             !ScreenTools.isShortScreen && headerLoader.sourceComponent !== null
    }

    Column {
        id:                  headingColumn
        anchors.topMargin:   m_margins
        anchors.top:         parent.top
        anchors.left:        parent.left
        anchors.rightMargin: m_margins
        anchors.right:       parent.right
        spacing:             m_margins
        visible:             !ScreenTools.isShortScreen && headerLoader.sourceComponent === null

        QUAVLabel {
            id:             pageNameLabel
            font.pointSize: ScreenTools.largeFontPointSize
            visible:        !popped
        }

        QUAVLabel {
            id: pageDescriptionLabel
            anchors.left:  parent.left
            anchors.right: parent.right
            wrapMode:      Text.WordWrap
        }
    }

    Item {
        id: mainContent
        anchors.topMargin: ScreenTools.defaultFontPixelHeight
        anchors.top:       headerLoader.sourceComponent === null ?
                           (headingColumn.visible ? headingColumn.bottom : parent.top): headerLoader.bottom
        anchors.bottom:    parent.bottom
        anchors.left:      parent.left
        anchors.right:     parent.right
        clip:              true
        Loader {
            id:            pageLoader
        }
    }

    QUAVColoredImage {
        id:                     floatIcon
        anchors.verticalCenter: headerLoader.visible ? headerLoader.verticalCenter : headingColumn.verticalCenter
        anchors.right:          parent.right
        width:                  ScreenTools.defaultFontPixelHeight*2
        height:                 width
        sourceSize.width:       width
        source:                 "/qmlimages/FloatingWindow.svg"
        fillMode:               Image.PreserveAspectFit
        color:                  quavPal.text
        visible:                allowPopout && !popped && !ScreenTools.isMobile

        MouseArea {
                                anchors.fill: parent
                                onClicked: popout()
        }
    }
}
