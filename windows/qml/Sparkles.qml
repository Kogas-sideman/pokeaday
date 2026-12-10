// Sparkles.qml - little stars that twinkle over a shiny Pokemon
import QtQuick

Item {
    id: sparkles
    // Where each star sits, as a share of the width and height, and when it twinkles
    readonly property var stars: [[0.18, 0.22, 0], [0.8, 0.18, 400], [0.86, 0.62, 900], [0.12, 0.7, 1300],
                                  [0.5, 0.1, 1700], [0.62, 0.86, 2100]]
    Repeater {
        model: sparkles.stars
        Icon {
            name: "star"
            color: Theme.gold
            width: 26; height: 26
            x: modelData[0] * sparkles.width - width / 2
            y: modelData[1] * sparkles.height - height / 2
            opacity: 0
            scale: 0.4
            SequentialAnimation on opacity {
                running: sparkles.visible; loops: Animation.Infinite
                PauseAnimation { duration: modelData[2] }
                NumberAnimation { to: 1; duration: 350 }
                NumberAnimation { to: 0; duration: 650 }
                PauseAnimation { duration: 1600 - modelData[2] % 1600 }
            }
            SequentialAnimation on scale {
                running: sparkles.visible; loops: Animation.Infinite
                PauseAnimation { duration: modelData[2] }
                NumberAnimation { to: 1; duration: 350 }
                NumberAnimation { to: 0.4; duration: 650 }
                PauseAnimation { duration: 1600 - modelData[2] % 1600 }
            }
        }
    }
}
