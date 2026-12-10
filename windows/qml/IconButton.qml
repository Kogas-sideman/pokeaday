// IconButton.qml - a small square button with an icon, like the ones in the header.
// Click it, or move to it with the arrow keys and press Enter.
import QtQuick

FocusScope {
    id: button
    property string icon
    property color iconColor: lit ? Theme.text : Theme.dim
    property color fill: Theme.panel
    property real iconSize: 22
    signal activated()

    width: 40
    height: 40
    activeFocusOnTab: true

    readonly property bool lit: activeFocus || mouse.containsMouse
    readonly property bool highlighted: activeFocus           // the red border shows where you are

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: button.fill
        border.width: button.activeFocus ? 2 : 1
        border.color: button.lit ? Theme.accent : Theme.line
    }
    Icon {
        anchors.centerIn: parent
        width: button.iconSize
        height: button.iconSize
        name: button.icon
        color: button.iconColor
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.activated()
    }
    Keys.onReturnPressed: button.activated()
    Keys.onEnterPressed: button.activated()
    Keys.onSpacePressed: button.activated()
}
