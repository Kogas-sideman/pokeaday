// NameBar.qml - the previous and next arrows, the Pokemon's name, and its number (and form, in gold).
// Choosing the name opens the list of every Pokemon.
import QtQuick
import Pokedex

FocusScope {
    id: bar
    height: 75
    signal listRequested()
    readonly property Item nameItem: name           // where the highlight starts

    readonly property var form: Dex.pokemon.forms[Dex.form]
    readonly property color typeColor: Theme.typeColor(form ? form.types[0] : "")

    // The background fades from the Pokemon's type color to black
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.mix("#080808", bar.typeColor, 0.36) }
            GradientStop { position: 1; color: Theme.mix("#080808", bar.typeColor, 0.12) }
        }
    }
    Rectangle { width: parent.width; height: 3; anchors.bottom: parent.bottom; color: bar.typeColor }

    IconButton {
        id: previous
        objectName: "previousButton"
        x: 9; y: 11; width: 57; height: 51
        icon: "left"; iconSize: 26
        iconColor: lit ? Theme.text : Theme.accent
        fill: lit ? Theme.mix(Theme.panel, Theme.accent, 0.25) : Theme.panel
        onActivated: Dex.previous()
    }

    FocusScope {
        id: name
        objectName: "nameButton"
        x: 75; width: parent.width - 202; height: parent.height
        activeFocusOnTab: true
        focus: true                                 // where you start
        readonly property bool lit: activeFocus || mouse.containsMouse
        readonly property bool highlighted: activeFocus
        Keys.onLeftPressed: Dex.previous()
        Keys.onRightPressed: Dex.next()

        Rectangle {                                     // shows where you are when using the keys
            anchors.fill: parent; anchors.margins: 6
            radius: 8; color: "transparent"
            border.width: 2; border.color: Theme.accent
            visible: name.activeFocus
        }
        Text {
            objectName: "nameText"
            y: 5; width: parent.width; height: 39
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
            text: Dex.pokemon.name ? Dex.pokemon.name.toUpperCase() : ""
            color: Theme.text
            elide: Text.ElideRight
            fontSizeMode: Text.HorizontalFit; minimumPixelSize: 20
            font { family: Theme.fontFamily; pixelSize: Theme.large; weight: Font.ExtraBold }
        }
        Row {
            y: 44
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Text {
                text: Dex.pokemon.number || ""
                color: Theme.soft
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 0.75 }
            }
            Text {
                text: Dex.form > 0 && bar.form ? bar.form.label : ""
                visible: text !== ""
                color: Theme.gold
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 0.75 }
            }
            Icon {                                      // it opens the list
                width: 16; height: 16; anchors.verticalCenter: parent.verticalCenter
                name: "down"; color: name.lit ? Theme.accent : Theme.soft
            }
        }
        MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: bar.listRequested() }
        Keys.onReturnPressed: bar.listRequested()
        Keys.onEnterPressed: bar.listRequested()
    }

    IconButton {                                // plays its cry
        id: cry
        objectName: "cryButton"
        x: parent.width - 118; y: 14; width: 46; height: 45
        icon: "cry"; iconSize: 22
        enabled: Cries.available
        opacity: enabled ? 1 : 0.35
        iconColor: lit ? Theme.text : Theme.soft
        onActivated: if (bar.form) Cries.play(bar.form.key, Dex.id)
    }

    IconButton {
        id: next
        objectName: "nextButton"
        x: parent.width - 66; y: 11; width: 57; height: 51
        icon: "right"; iconSize: 26
        iconColor: lit ? Theme.text : Theme.accent
        fill: lit ? Theme.mix(Theme.panel, Theme.accent, 0.25) : Theme.panel
        onActivated: Dex.next()
    }
}
