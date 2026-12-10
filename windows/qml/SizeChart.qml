// SizeChart.qml - the Pokemon standing next to a person 1.7 m (5'7") tall, to scale
import QtQuick
import QtQuick.Shapes
import Pokedex

Item {
    id: chart
    objectName: "sizeChart"
    property bool shiny: false

    readonly property real personM: 1.7
    readonly property var form: Dex.pokemon.forms[Dex.form]
    readonly property real tall: form ? form.heightM : 0
    readonly property color typeColor: Theme.typeColor(form ? form.types[0] : "")
    readonly property string path: form ? ((shiny && form.pictures.art_s) ? form.pictures.art_s : form.pictures.art) : ""

    readonly property real ceiling: 20
    readonly property real floor: height - 93
    readonly property real artShape: art.implicitHeight > 0 ? art.implicitWidth / art.implicitHeight : 1
    readonly property real personShape: 94 / 220
    // How many pixels is a meter? Both have to fit, in height and side by side.
    readonly property real perMeter: Math.min((floor - ceiling - 20) / Math.max(tall, personM),
                                              (width - 111) / Math.max(0.01, tall * artShape + personM * personShape))
    readonly property real personHeight: Math.max(3, personM * perMeter)
    readonly property real pokemonHeight: Math.max(2, tall * perMeter)

    function feetAndInches(m) {
        const inches = Math.round(m * 39.3701)
        return Math.floor(inches / 12) + "'" + (inches % 12) + "\""
    }
    readonly property string personLabel: feetAndInches(personM)
    readonly property string pokemonLabel: feetAndInches(tall) + " / " + tall.toFixed(1) + " m"

    // Lines at a round distance, so there are about 2 to 6 of them
    readonly property real step: {
        for (const s of [0.5, 1, 2, 5, 10, 20, 50]) if ((floor - ceiling) / (s * perMeter) <= 6) return s
        return 50
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.bg }
            GradientStop { position: 1; color: Theme.mix(Theme.bg, chart.typeColor, 0.12) }
        }
    }

    Repeater {
        model: chart.tall > 0 ? Math.max(0, Math.floor((chart.floor - chart.ceiling - 10) / (chart.step * chart.perMeter))) : 0
        Item {
            y: Math.round(chart.floor - (index + 1) * chart.step * chart.perMeter)
            width: chart.width
            Shape {
                ShapePath {
                    strokeColor: Qt.rgba(1, 1, 1, 0.28); strokeWidth: 1
                    strokeStyle: ShapePath.DashLine; dashPattern: [4, 4]
                    startX: 69; startY: 0.5
                    PathLine { x: chart.width - 12; y: 0.5 }
                }
            }
            Text {
                x: 12; y: -12
                text: ((index + 1) * chart.step).toFixed(chart.step < 1 ? 1 : 0) + "m"
                color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
            }
        }
    }

    readonly property real gap: (width - 69 - personHeight * personShape - pokemonHeight * artShape) / 3
    Icon {
        visible: chart.tall > 0
        name: "person"; color: Theme.person
        x: 69 + chart.gap
        y: chart.floor - height
        height: chart.personHeight; width: height * chart.personShape
    }
    Image {
        id: art
        visible: chart.tall > 0
        x: 69 + chart.gap * 2 + chart.personHeight * chart.personShape
        y: chart.floor - height
        height: chart.pokemonHeight; width: height * chart.artShape
        mipmap: true
        source: Pictures.revision >= 0 ? Pictures.url(chart.path) : ""
    }
    Nothing { visible: chart.tall <= 0; text: "No size data" }
    Nothing { visible: chart.tall > 0 && art.status !== Image.Ready; text: "Loading..." }

    Rectangle { y: chart.floor; width: parent.width; height: 3; color: chart.typeColor }

    Text {
        x: 24; y: chart.floor + 15
        text: "PERSON"; color: Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
    }
    Text {
        x: 24; y: chart.floor + 42
        text: chart.personLabel; color: Theme.person
        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
    }
    Text {
        anchors.right: parent.right; anchors.rightMargin: 24; y: chart.floor + 15
        text: (Dex.pokemon.name || "").toUpperCase(); color: Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
    }
    Text {
        anchors.right: parent.right; anchors.rightMargin: 24; y: chart.floor + 42
        text: chart.pokemonLabel; color: Theme.text
        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
    }
}
