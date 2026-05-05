import QtQuick                      2.12
import QtQuick.Window               2.12

Item {
    id:         m_root
    width:      m_pipSize
    height:     m_pipSize*(9/16)
    visible:    item2

    property var    item1:                  null    // Required
    property var    item2:                  null    // Optional, may come and go

    property real m_pipSize: parent.width * 0.2

    onItem2Changed: m_initForItems()

    function m_initForItems() {
        item1.pipState.state = item1.pipState.fullState
        item1.visible        = true
    }
}
