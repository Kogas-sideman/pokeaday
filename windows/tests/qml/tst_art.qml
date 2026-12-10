// The big picture: it follows the art style chosen in the settings, pixel sprites move or hold
// still, a placeholder shows while a picture downloads, and RANDOM and TODAY work.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Art"
    when: windowShown

    Component { id: mainScreen; Main {} }
    property var window
    property var panel

    function init() {
        window = createTemporaryObject(mainScreen, null)
        panel = findChild(window.stage, "artPanel")
        verify(panel !== null)
        Settings.movingSprites = true
        Settings.artStyle = 0
    }

    function test_styleFromSettings() {
        Dex.goTo(6)
        Settings.artStyle = 0
        compare(panel.picturePath, "other/official-artwork/6.png")
        Settings.artStyle = 2
        compare(panel.picturePath, "other/home/6.png")
        Settings.artStyle = 1
        compare(panel.picturePath, "versions/generation-v/black-white/animated/6.gif")
    }

    function test_stillSprites() {
        Dex.goTo(6)
        Settings.artStyle = 1
        Settings.movingSprites = false
        verify(!panel.moving)
        verify(panel.picturePath.endsWith(".png"), panel.picturePath)
    }

    function test_movingSprites() {
        Dex.goTo(6)
        Settings.artStyle = 1
        Settings.movingSprites = true
        verify(panel.moving)
        verify(panel.picturePath.endsWith(".gif"), panel.picturePath)
    }

    function test_shinyPicture() {
        Dex.goTo(6)
        panel.shiny = true
        compare(panel.picturePath, "other/official-artwork/shiny/6.png")
        panel.shiny = false
    }

    function test_noAnimationFallsBack() {
        Dex.goTo(484)               // Palkia's Origin Forme has no moving sprite
        Dex.chooseForm(1)
        Settings.artStyle = 1
        verify(!panel.moving)
        verify(panel.picturePath.endsWith(".png"), panel.picturePath)
    }

    function test_placeholder() {
        Settings.artStyle = 2
        Dex.goTo(778)               // not downloaded yet: the placeholder shows, the words still do
        verify(panel.placeholderVisible)
        compare(findChild(window.stage, "nameText").text, "MIMIKYU")
        verify(findChild(window.stage, "typeBadges").count >= 1)
    }

    function test_footer() {
        Dex.goTo(1)
        findChild(window.stage, "randomButton").activated()
        verify(Dex.id >= 1 && Dex.id <= 1025)
        findChild(window.stage, "todayButton").activated()
        compare(Dex.id, Dex.todayId)
    }

    function test_nameBarArrows() {
        Dex.goTo(25)
        findChild(window.stage, "nextButton").activated()
        compare(Dex.id, 26)
        findChild(window.stage, "previousButton").activated()
        compare(Dex.id, 25)
    }
}
