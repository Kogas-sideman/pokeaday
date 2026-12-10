// The window: the stage always fits with black bars, the window modes work, and the countdown counts.
import QtQuick
import QtQuick.Window
import QtTest
import Pokedex

TestCase {
    name: "Window"
    when: windowShown

    Component { id: mainScreen; Main {} }

    function makeWindow() {
        const w = createTemporaryObject(mainScreen, null)
        verify(w !== null)
        return w
    }

    function test_stageLetterboxes() {
        const w = makeWindow()
        const sizes = [[320, 240], [960, 540], [1920, 1080], [3840, 2160], [2560, 1080], [540, 960]]
        for (const size of sizes) {
            w.width = size[0]
            w.height = size[1]
            const stage = w.stage
            tryVerify(() => Math.abs(stage.scale - Math.min(size[0] / 1280, size[1] / 720)) < 0.001)
            verify(stage.scale * 1280 <= size[0] + 0.5, "too wide at " + size)
            verify(stage.scale * 720 <= size[1] + 0.5, "too tall at " + size)
            // centered: the same gap on both sides
            const topLeft = stage.mapToItem(w.contentItem, 0, 0)
            const bottomRight = stage.mapToItem(w.contentItem, 1280, 720)
            fuzzyCompare(topLeft.x, size[0] - bottomRight.x, 1)
            fuzzyCompare(topLeft.y, size[1] - bottomRight.y, 1)
        }
    }

    function test_windowModes() {
        const w = makeWindow()
        Settings.windowMode = 1
        tryVerify(() => (w.flags & Qt.FramelessWindowHint) !== 0)
        Settings.windowMode = 2
        tryVerify(() => w.visibility === Window.FullScreen)
        Settings.windowMode = 0
        tryVerify(() => w.visibility !== Window.FullScreen && (w.flags & Qt.FramelessWindowHint) === 0)
        Settings.alwaysOnTop = true
        tryVerify(() => (w.flags & Qt.WindowStaysOnTopHint) !== 0)
        Settings.alwaysOnTop = false
        tryVerify(() => (w.flags & Qt.WindowStaysOnTopHint) === 0)
    }

    function test_remembersWhereItWas() {
        Settings.windowMode = 0
        Settings.setWindowGeometry(50, 40, 640, 360)
        const w = makeWindow()
        tryCompare(w, "width", 640)
        compare(w.height, 360)
        compare(w.x, 50)
        compare(w.y, 40)
        w.width = 700
        tryCompare(Settings, "windowWidth", 700, 3000)      // saved a moment after it changes
    }

    function test_closeButtonOnlyInAWindow() {
        const w = makeWindow()
        Settings.windowMode = 0
        verify(findChild(w.stage, "closeButton").visible)
        Settings.windowMode = 2
        tryVerify(() => !findChild(w.stage, "closeButton").visible)
        Settings.windowMode = 0
    }

    // The settings show which version this is, the same one the release has
    function test_versionShown() {
        const w = makeWindow()
        verify(/^\d+\.\d+\.\d+$/.test(Qt.application.version), "version: " + Qt.application.version)
        compare(findChild(w.stage, "versionText").text, "VERSION " + Qt.application.version)
    }

    function test_countdown() {
        const w = makeWindow()
        const countdown = findChild(w.stage, "countdown")
        verify(countdown !== null)
        verify(/^\d\d:\d\d:\d\d$/.test(countdown.time), countdown.time)
        const parts = countdown.time.split(":").map(Number)
        const left = parts[0] * 3600 + parts[1] * 60 + parts[2]
        const expected = (Dex.nextDay - new Date()) / 1000
        verify(Math.abs(left - expected) < 3, left + " vs " + expected)
        compare(countdown.label, Dex.shinyDay ? "SHINY DAY!  NEXT IN" : "NEXT POKÉMON IN")
    }
}
