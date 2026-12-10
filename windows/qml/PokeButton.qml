// PokeButton.qml - a wide button with an icon and a word, like RANDOM and TODAY
import QtQuick

FocusScope {
    id: button
    property string text
    property string icon
    signal activated()

    height: 50
    activeFocusOnTab: true
    readonly property bool lit: activeFocus || mouse.containsMouse
    readonly property bool highlighted: activeFocus

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: button.lit ? Theme.mix(Theme.panel, Theme.accent, 0.2) : Theme.panel
        border.width: button.activeFocus ? 2 : 1
        border.color: button.lit ? Theme.accent : Theme.line
    }
    Row {
        anchors.centerIn: parent
        spacing: 12
        Icon { width: 22; height: 22; name: button.icon; color: button.lit ? Theme.text : Theme.soft; anchors.verticalCenter: parent.verticalCenter }
        Text {
            text: button.text
            color: button.lit ? Theme.text : Theme.soft
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2.5 }
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: button.activated() }
    Keys.onReturnPressed: button.activated()
    Keys.onEnterPressed: button.activated()
    Keys.onSpacePressed: button.activated()
}
