// Theme.qml - the colors, sizes and font every screen uses. The colors are the old app's.
pragma Singleton
import QtQuick

QtObject {
    readonly property color bg: "#0A0A0A"
    readonly property color surface: "#131318"
    readonly property color panel: "#1B1B1E"
    readonly property color line: "#333338"
    readonly property color accent: "#E0453A"
    readonly property color plate: "#D03A30"
    readonly property color text: "#F2F2F2"
    readonly property color soft: "#C4C4C8"
    readonly property color dim: "#93939A"
    readonly property color black: "#111111"
    readonly property color gold: "#FFDD57"
    readonly property color person: "#8FA3B5"

    readonly property string fontFamily: "JetBrains Mono"

    // Text sizes, 1.5 times the old window's, since the stage is 1.5 times bigger
    readonly property int small: 17         // labels, bold
    readonly property int body: 20
    readonly property int reading: 21       // Pokedex entries
    readonly property int medium: 22        // titles, extra bold
    readonly property int large: 33         // the Pokemon's name

    readonly property var typeColors: ({
        normal: "#A8A77A", fire: "#EE8130", water: "#6390F0", electric: "#F7D02C", grass: "#7AC74C",
        ice: "#96D9D6", fighting: "#C22E28", poison: "#A33EA1", ground: "#E2BF65", flying: "#A98FF3",
        psychic: "#F95587", bug: "#A6B91A", rock: "#B6A136", ghost: "#735797", dragon: "#6F35FC",
        dark: "#705746", steel: "#B7B7CE", fairy: "#D685AD"
    })

    // "amount" is how much of b, from 0 to 1, like mix() in the old app
    function mix(a, b, amount) {
        return Qt.rgba(a.r + (b.r - a.r) * amount, a.g + (b.g - a.g) * amount, a.b + (b.b - a.b) * amount, 1)
    }

    function typeColor(name) {
        return typeColors[name] !== undefined ? typeColors[name] : dim
    }
}
