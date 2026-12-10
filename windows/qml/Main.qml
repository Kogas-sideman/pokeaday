// Main.qml - the window. Everything is laid out on a 1280 x 720 "stage" that grows or
// shrinks to fit the window or the TV, with black bars when the shapes don't match.
import QtQuick
import QtQuick.Window
import Pokedex

Window {
    id: window
    width: 960
    height: 540
    title: "Pokédex"
    color: "black"

    readonly property Item stage: stageItem
    readonly property bool fullscreen: Settings.tv || Settings.windowMode === 2

    flags: Qt.Window
           | (Settings.windowMode === 1 ? Qt.FramelessWindowHint : 0)
           | (Settings.alwaysOnTop ? Qt.WindowStaysOnTopHint : 0)

    // Full screen or a normal window. Done here instead of as a fixed rule, so the window can show itself.
    function applyMode() {
        if (fullscreen) showFullScreen()
        else showNormal()
    }
    onFullscreenChanged: applyMode()

    // Opens where it was last time, as long as that's still on the screen
    Component.onCompleted: {
        if (Settings.windowWidth > 0) {
            width = Math.min(Settings.windowWidth, Screen.desktopAvailableWidth)
            height = Math.min(Settings.windowHeight, Screen.desktopAvailableHeight)
            if (Settings.windowX + 100 <= Screen.desktopAvailableWidth && Settings.windowX + width >= 100
                    && Settings.windowY >= 0 && Settings.windowY + 50 <= Screen.desktopAvailableHeight) {
                x = Settings.windowX
                y = Settings.windowY
            }
        }
        applyMode()
    }

    // ...and remembers where it is a moment after it's moved or resized (not while full screen)
    Timer {
        id: remember
        interval: 1000
        onTriggered: if (window.visibility === Window.Windowed) Settings.setWindowGeometry(window.x, window.y, window.width, window.height)
    }
    onXChanged: remember.restart()
    onYChanged: remember.restart()
    onWidthChanged: remember.restart()
    onHeightChanged: remember.restart()

    Stage {
        id: stageItem
        objectName: "stage"
        scale: Math.min(window.width / width, window.height / height)
        anchors.centerIn: parent
    }
}
