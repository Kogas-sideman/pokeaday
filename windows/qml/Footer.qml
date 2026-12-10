// Footer.qml - RANDOM and TODAY
import QtQuick
import Pokedex

Rectangle {
    id: footer
    height: 74
    color: Theme.bg
    Rectangle { width: parent.width; height: 1; color: Theme.line }

    PokeButton {
        id: random
        objectName: "randomButton"
        x: 12; y: 12; width: (footer.width - 36) / 2
        text: "RANDOM"; icon: "shuffle"
        onActivated: Dex.random()
        KeyNavigation.right: today
    }
    PokeButton {
        id: today
        objectName: "todayButton"
        x: random.x + random.width + 12; y: 12; width: random.width
        text: "TODAY"; icon: "sun"
        onActivated: Dex.today()
        KeyNavigation.left: random
    }
}
