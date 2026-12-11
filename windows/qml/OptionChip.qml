// OptionChip.qml - one choice in the settings menu, like "Johto" or "Fullscreen"
import QtQuick

FocusScope {
    id: chip
    property string text
    property bool chosen: false
    signal activated()

    width: Math.max(120, label.implicitWidth + 40)
    height: 48
    activeFocusOnTab: true
    readonly property bool lit: activeFocus || mouse.containsMouse
    readonly property bool highlighted: activeFocus

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: chip.chosen ? Theme.mix(Theme.panel, Theme.accent, 0.35) : chip.lit ? Theme.mix(Theme.panel, Theme.accent, 0.12) : Theme.panel
        border.width: chip.activeFocus ? 3 : 1
        border.color: chip.activeFocus ? Theme.text : chip.chosen ? Theme.accent : Theme.line
    }
    Text {
        id: label
        objectName: "chipLabel"
        anchors.centerIn: parent
        // A narrow chip (like the biome chips) shrinks the words a little instead of running over
        width: chip.width - 16
        height: chip.height
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: Theme.small - 4
        text: chip.text
        color: chip.chosen || chip.lit ? Theme.text : Theme.soft
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1 }
    }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: chip.activated() }
    Keys.onReturnPressed: chip.activated()
    Keys.onEnterPressed: chip.activated()
    Keys.onSpacePressed: chip.activated()
}
