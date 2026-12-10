// The tabs, and the DEX and STATS pages.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Pages"
    visible: true                   // so what's on it counts as showing
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage

    function init() {
        Settings.region = ""
        stage = createTemporaryObject(stageMaker, this)
        stage.forceActiveFocus()
    }

    function test_pageKeys() {
        const tabs = findChild(stage, "pageTabs")
        compare(tabs.current, 0)                    // DEX
        keyClick(Qt.Key_PageDown)
        compare(tabs.current, 1)                    // STATS
        for (let i = 0; i < 4; i++) keyClick(Qt.Key_PageDown)
        compare(tabs.current, 0)                    // round again
        keyClick(Qt.Key_PageUp)
        compare(tabs.current, 4)                    // MORE
    }

    function test_entryArrows() {
        Dex.goTo(6)
        const page = findChild(stage, "dexPage")
        const total = Dex.entries.length
        compare(page.counter, "1 / " + total)
        page.turn(1)
        compare(page.counter, "2 / " + total)
        page.turn(-1)
        page.turn(-1)
        compare(page.counter, total + " / " + total)   // wraps round
        Dex.next()
        compare(page.counter, "1 / " + Dex.entries.length)
    }

    function test_gameNames() {
        Dex.goTo(6)
        const page = findChild(stage, "dexPage")
        compare(page.games, "Red / Blue")
        compare(Dex.gameName("lets-go-pikachu"), "Let's Go Pikachu")
    }

    function test_regionNote() {
        const note = findChild(stage, "regionNote")
        Settings.region = "Kanto"
        Dex.goTo(906)                               // Sprigatito: none from Kanto
        verify(note.visible)
        compare(note.text, "No Kanto entries. Showing all.")
        Dex.goTo(6)
        verify(!note.visible)
        Settings.region = ""
    }

    function test_stats() {
        Dex.goTo(6)
        const page = findChild(stage, "statsPage")
        compare(page.total, 534)
        compare(page.weightLines(90.5), ["90.5 kg", "199.5 lb"])
        compare(page.weightLines(0), ["???", "Unknown"])
        compare(page.heightLines(1.7), ["1.7 m", "5'7\""])
    }
}
