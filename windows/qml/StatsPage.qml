// StatsPage.qml - base stats as bars, height, weight and abilities
import QtQuick
import Pokedex

Item {
    id: page
    objectName: "statsPage"

    readonly property var form: Dex.pokemon.forms[Dex.form]
    readonly property var stats: form ? form.stats : [0, 0, 0, 0, 0, 0]
    readonly property int total: stats.reduce((a, b) => a + b, 0)
    readonly property var names: ["HP", "ATK", "DEF", "SPA", "SPD", "SPE"]

    function heightLines(m) {
        const inches = Math.round(m * 39.3701)
        return [m.toFixed(1) + " m", Math.floor(inches / 12) + "'" + (inches % 12) + "\""]
    }
    function weightLines(kg) {
        return kg > 0 ? [kg.toFixed(1) + " kg", (kg * 2.20462).toFixed(1) + " lb"] : ["???", "Unknown"]
    }

    component Heading: Text {
        color: Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2.25 }
    }
    component Fact: Panel {
        property string title
        property var lines: ["", ""]
        width: (page.width - 36) / 2; height: 99
        Heading { x: 18; y: 11; text: title }
        Text {
            x: 18; y: 34; text: lines[0]; color: Theme.text
            font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
        }
        Text {
            x: 18; y: 66; text: lines[1]; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
        }
    }

    Heading { x: 18; y: 15; text: "BASE STATS" }
    Text {
        anchors.right: parent.right; anchors.rightMargin: 18; y: 15
        text: "TOTAL " + page.total
        color: Theme.accent
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
    }

    // Bars made of blocks, going from red to green. 255 is the highest possible.
    Column {
        x: 18; y: 54
        spacing: 9
        Repeater {
            model: 6
            Row {
                id: statRow
                readonly property int value: Math.max(0, Math.min(255, page.stats[index]))
                readonly property int filled: Math.min(20, Math.max(value > 0 ? 1 : 0, Math.round(value * 20 / 255)))
                readonly property color color: Qt.hsva(Math.min(120, value * 120 / 180) / 360, 190 / 255, 205 / 255, 1)
                Text {
                    width: 60; text: page.names[index]; color: Theme.soft
                    font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                }
                Text {
                    width: 54; horizontalAlignment: Text.AlignRight; text: page.stats[index]; color: Theme.text
                    font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                }
                Item { width: 18; height: 1 }
                Row {
                    spacing: 4
                    anchors.verticalCenter: parent.verticalCenter
                    Repeater {
                        model: 20
                        Rectangle {
                            readonly property bool on: index < statRow.filled
                            width: 15.6; height: 21
                            color: on ? statRow.color : Theme.panel
                            Rectangle { visible: parent.on; width: parent.width; height: 3; color: Qt.rgba(1, 1, 1, 0.5) }
                            Rectangle { visible: parent.on; width: parent.width; height: 3; anchors.bottom: parent.bottom; color: Qt.rgba(0, 0, 0, 0.45) }
                        }
                    }
                }
            }
        }
    }

    Row {
        x: 12; y: 312; spacing: 12
        Fact { title: "HEIGHT"; lines: page.heightLines(page.form ? page.form.heightM : 0) }
        Fact { title: "WEIGHT"; lines: page.weightLines(page.form ? page.form.weightKg : 0) }
    }

    Panel {
        x: 12; y: 423; width: parent.width - 24; height: parent.height - y - 12
        Heading { x: 18; y: 12; text: "ABILITIES" }
        Column {
            x: 18; y: 45; spacing: 6
            Text {
                visible: !page.form || page.form.abilities.length === 0
                text: "Unknown"; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.body }
            }
            Repeater {
                model: page.form ? page.form.abilities : []
                Row {
                    spacing: 15
                    readonly property bool hidden: modelData.endsWith(" (hidden)")
                    Text {
                        text: modelData.replace(" (hidden)", ""); color: Theme.text
                        font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                    }
                    Text {
                        visible: parent.hidden; text: "HIDDEN"; color: Theme.gold
                        anchors.baseline: parent.children[0].baseline
                        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
                    }
                }
            }
        }
    }
}
