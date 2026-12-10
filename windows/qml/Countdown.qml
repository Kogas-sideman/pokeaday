// Countdown.qml - "NEXT POKÉMON IN 13:17:46", counting down to midnight. Gold on a shiny day.
import QtQuick
import Pokedex

Row {
    id: countdown
    objectName: "countdown"
    spacing: 12

    property string time: "00:00:00"
    readonly property string label: Dex.shinyDay ? "SHINY DAY!  NEXT IN" : "NEXT POKÉMON IN"

    function refresh() {
        const left = Math.max(0, Math.floor((Dex.nextDay - new Date()) / 1000))
        const two = n => (n < 10 ? "0" : "") + n
        time = two(Math.floor(left / 3600)) + ":" + two(Math.floor(left / 60) % 60) + ":" + two(left % 60)
    }

    Component.onCompleted: refresh()
    Timer { interval: 1000; running: true; repeat: true; onTriggered: countdown.refresh() }
    Connections { target: Dex; function onDayChanged() { countdown.refresh() } }

    Text {
        text: countdown.label
        color: Dex.shinyDay ? Theme.gold : Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
    }
    Text {
        text: countdown.time
        color: Theme.accent
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
    }
}
