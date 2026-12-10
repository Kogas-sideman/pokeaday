// Header.qml - the red lid across the top: the light, POKÉDEX, the countdown and the buttons.
import QtQuick
import QtQuick.Shapes
import QtQuick.Window
import Pokedex

Rectangle {
    id: header
    width: 1280
    height: 56
    color: Theme.surface

    signal biomeRequested()
    signal cardRequested()
    signal trackerRequested()
    signal settingsRequested()

    // Drag the window by its lid when it has no frame of its own
    MouseArea {
        anchors.fill: parent
        onPressed: if (Settings.windowMode === 1 && header.Window.window) header.Window.window.startSystemMove()
    }

    // A red plate with a slanted end, like the lid of the device
    Shape {
        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 0; y1: 0; x2: 0; y2: 56
                GradientStop { position: 0; color: Theme.plate }
                GradientStop { position: 1; color: Qt.darker(Theme.plate, 1.66) }
            }
            startX: 0; startY: 0
            PathLine { x: 234; y: 0 }
            PathLine { x: 203; y: 56 }
            PathLine { x: 0; y: 56 }
        }
        ShapePath {
            strokeColor: "transparent"
            fillColor: Qt.rgba(Theme.plate.r, Theme.plate.g, Theme.plate.b, 0.7)
            startX: 242; startY: 0
            PathLine { x: 247; y: 0 }
            PathLine { x: 216; y: 56 }
            PathLine { x: 211; y: 56 }
        }
    }
    Rectangle { width: 234; height: 1; color: Qt.rgba(1, 1, 1, 0.25) }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.black }

    Light { x: 31 - width / 2; y: 26 - height / 2; radius: 14 }
    Text {                                          // its shadow, then the words
        x: 59; y: 3; height: 56
        verticalAlignment: Text.AlignVCenter
        text: "POKÉDEX"
        color: Qt.darker(Theme.plate, 2.8)
        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold; letterSpacing: 3 }
    }
    Text {
        x: 57; y: 0; height: 56
        verticalAlignment: Text.AlignVCenter
        text: "POKÉDEX"
        color: Theme.text
        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold; letterSpacing: 3 }
    }

    Countdown {
        anchors.right: buttons.left
        anchors.rightMargin: 24
        anchors.verticalCenter: parent.verticalCenter
    }

    Row {
        id: buttons
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        IconButton { objectName: "biomeButton"; icon: "leaf"; onActivated: header.biomeRequested() }
        IconButton { objectName: "cardButton"; icon: "card"; onActivated: header.cardRequested() }
        IconButton { objectName: "trackerButton"; icon: "grid"; onActivated: header.trackerRequested() }
        IconButton { objectName: "settingsButton"; icon: "gear"; onActivated: header.settingsRequested() }
        IconButton {
            objectName: "closeButton"
            icon: "close"
            visible: !Settings.tv && Settings.windowMode !== 2          // nothing to close on a TV
            onActivated: Qt.quit()
        }
    }
}
