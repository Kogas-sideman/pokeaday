// DexPage.qml - the Pokedex entries, one at a time. Up and Down (or the arrows) go through them.
import QtQuick
import Pokedex

FocusScope {
    id: page
    objectName: "dexPage"

    property int entry: 0
    signal biomeRequested(string id)
    Connections { target: Dex; function onChanged() { page.entry = 0 } }

    readonly property var current: Dex.entries[Math.min(entry, Dex.entries.length - 1)]
    readonly property string counter: (Dex.entries.length ? entry + 1 : 0) + " / " + Dex.entries.length
    readonly property string games: current ? current.games.map(g => Dex.gameName(g)).join(" / ") : ""

    // Next or previous entry, going round at the ends
    function turn(by) {
        if (Dex.entries.length) entry = (entry + by + Dex.entries.length) % Dex.entries.length
    }

    Panel {
        anchors.fill: parent
        anchors.margins: 12
        anchors.bottomMargin: 70                    // room for LIVES IN

        Flow {                                          // "Red / Blue", each in its game's color
            id: gameNames
            x: 18; y: 14; width: parent.width - 36
            spacing: 0
            Repeater {
                model: page.current ? page.current.games : []
                Text {
                    text: (index > 0 ? " / " : "") + Dex.gameName(modelData)
                    color: Dex.gameColor(modelData)
                    font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.Bold }
                }
            }
        }
        Rectangle { x: 18; y: gameNames.y + gameNames.height + 10; width: parent.width - 36; height: 1; color: Theme.line }

        Text {
            id: entryText
            x: 18; y: gameNames.y + gameNames.height + 26
            width: parent.width - 36
            height: parent.height - y - 80
            text: page.current ? page.current.text : ""
            color: Theme.text
            wrapMode: Text.WordWrap
            lineHeight: 1.35
            elide: Text.ElideRight
            fontSizeMode: Text.VerticalFit; minimumPixelSize: 15
            font { family: Theme.fontFamily; pixelSize: Theme.reading; weight: Font.DemiBold }
        }

        Text {
            objectName: "regionNote"
            visible: Dex.entriesFellBack
            x: 18; y: parent.height - 92; width: parent.width - 36
            text: "No " + Settings.region + " entries. Showing all."
            color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: 15 }
        }

        IconButton {
            id: previous
            objectName: "entryPrevious"
            x: 12; y: parent.height - height - 12; width: 64; height: 44
            icon: "left"; iconSize: 20
            iconColor: lit ? Theme.text : Theme.accent
            onActivated: page.turn(-1)
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: previous.verticalCenter
            text: page.counter
            color: Theme.soft
            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
        }
        IconButton {
            objectName: "entryNext"
            x: parent.width - width - 12; y: previous.y; width: 64; height: 44
            icon: "right"; iconSize: 20
            iconColor: lit ? Theme.text : Theme.accent
            onActivated: page.turn(1)
        }
    }

    // ===================== LIVES IN =====================
    // Where it lives: each biome opens a page of everyone else who lives there
    Row {
        x: 12; y: parent.height - 58
        spacing: 10
        Text {
            height: 48; verticalAlignment: Text.AlignVCenter
            text: "LIVES IN"; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
        }
        Repeater {
            model: 2
            OptionChip {
                objectName: "livesIn" + index
                readonly property string biome: Dex.livesHere[index] || ""
                visible: biome !== ""
                text: ((Dex.biomes.find(b => b.id === biome) || { name: "" }).name) + "  ›"
                onActivated: page.biomeRequested(biome)
            }
        }
    }
}
