// AnatomyPage.qml - the Pokemon's body: its size next to a person, its average height and weight,
// its shape and color, how many are male or female, and the breeding facts (egg groups, hatching,
// growth and catch rate)
import QtQuick
import Pokedex

Item {
    id: page
    objectName: "anatomyPage"
    property bool shiny: false

    readonly property var form: Dex.pokemon.forms[Dex.form]
    readonly property var body: Dex.pokemon.anatomy || ({})
    readonly property var eggGroups: body.eggGroups || []
    readonly property int female: body.female === undefined ? -1 : body.female

    readonly property color maleColor: "#5B8DEF"
    readonly property color femaleColor: "#E8739A"

    // The experience a Pokemon needs to reach level 100, by growth rate
    readonly property var expToHundred: ({
        "Erratic": 600000, "Fast": 800000, "Medium Fast": 1000000,
        "Medium Slow": 1059860, "Slow": 1250000, "Fluctuating": 1640000
    })

    function withCommas(n) {                // 1059860 -> "1,059,860"
        let digits = Math.round(n).toString(), out = ""
        while (digits.length > 3) {
            out = "," + digits.slice(-3) + out
            digits = digits.slice(0, -3)
        }
        return digits + out
    }
    function feetAndInches(m) {
        const inches = Math.round(m * 39.3701)
        return Math.floor(inches / 12) + "'" + (inches % 12) + "\""
    }
    function catchWords(rate) {
        return rate >= 200 ? "Easy to catch" : rate >= 100 ? "Fairly easy" : rate >= 46 ? "Fairly hard"
             : rate >= 4 ? "Hard to catch" : "Very hard to catch"
    }

    // A box with a title, a big line and a small line. "text" is both lines together.
    component Fact: Panel {
        property string title
        property string big
        property string small
        readonly property string text: [big, small].filter(s => s !== "").join(" · ")
        readonly property real contentWidth: Math.max(bigLine.contentWidth, smallLine.contentWidth) + 28
        width: (page.width - 36) / 2; height: 78
        Text {
            x: 14; y: 8; text: parent.title; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
        }
        Text {
            id: bigLine
            x: 14; y: 28; text: parent.big; color: Theme.text
            font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
        }
        Text {
            id: smallLine
            x: 14; y: 54; text: parent.small; color: Theme.soft
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
        }
    }

    SizeChart { width: parent.width; height: 300; shiny: page.shiny }

    // Pokedex heights and weights are averages: real ones vary
    Text {
        objectName: "averageText"
        x: 24; y: 302
        text: page.form ? "AVERAGE  " + page.form.heightM.toFixed(1) + " m (" + feetAndInches(page.form.heightM) + ") · "
                          + page.form.weightKg.toFixed(1) + " kg (" + (page.form.weightKg * 2.20462).toFixed(1) + " lb)" : ""
        color: Theme.soft
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1 }
    }

    Grid {
        x: 12; y: 336
        columns: 2; columnSpacing: 12; rowSpacing: 6

        Fact {
            objectName: "bodyText"
            title: "BODY"
            readonly property var defaultParts: [page.body.shape || "", page.body.color || ""]
            property var parts: defaultParts
            big: parts[0] || parts[1] || "—"
            small: parts[0] && parts[1] ? parts[1] : ""
        }

        Fact {
            objectName: "genderText"
            title: "GENDER"
            readonly property real percent: page.female * 12.5
            big: page.female < 0 ? "No gender" : ""
            small: page.female < 0 ? "" : page.female === 0 ? "100% ♂" : page.female === 8 ? "100% ♀"
                 : (100 - percent) + "% ♂ · " + percent + "% ♀"
            Rectangle {
                objectName: "genderBar"
                readonly property real femalePercent: Math.max(0, page.female * 12.5)
                visible: page.female >= 0
                x: 14; y: 33; width: parent.width - 28; height: 14; radius: 7
                color: page.maleColor
                Rectangle {
                    anchors.right: parent.right
                    width: parent.width * parent.femalePercent / 100; height: parent.height; radius: 7
                    color: page.femaleColor
                }
            }
        }

        Fact {
            title: "EGG GROUPS"
            Row {
                x: 14; y: 34; spacing: 8
                Repeater {
                    model: page.eggGroups
                    Rectangle {
                        width: label.contentWidth + 20; height: 30; radius: 15
                        color: Theme.surface
                        border.width: 1; border.color: Theme.line
                        Text {
                            id: label
                            objectName: "eggGroup" + index
                            anchors.centerIn: parent
                            text: modelData; color: Theme.text
                            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                        }
                    }
                }
            }
        }

        Fact {
            objectName: "hatchText"
            title: "HATCHING"
            readonly property bool ditto: page.eggGroups.indexOf("Ditto") >= 0
            readonly property bool cantBreed: page.eggGroups.indexOf("Undiscovered") >= 0
            readonly property string steps: page.withCommas((page.body.eggCycles || 0) * 257)
            // Legendaries never hatch; babies hatch, but can't breed themselves
            big: ditto ? "Any partner" : cantBreed ? "Can't breed"
               : (page.body.eggCycles || 0) + " egg cycles"
            small: ditto ? "almost every Pokémon"
                 : cantBreed ? (Dex.pokemon.rank === "" && page.body.eggCycles ? steps + " steps to hatch" : "")
                 : "about " + steps + " steps"
        }

        Fact {
            objectName: "growthText"
            title: "GROWTH"
            big: page.body.growth || "—"
            small: page.expToHundred[page.body.growth] ? "Lv. 100: " + page.withCommas(page.expToHundred[page.body.growth]) + " exp" : ""
        }

        Fact {
            objectName: "catchText"
            title: "CATCH RATE"
            big: page.body.catchRate === undefined ? "—" : page.body.catchRate + " / 255"
            small: page.body.catchRate === undefined ? "" : page.catchWords(page.body.catchRate)
        }
    }
}
