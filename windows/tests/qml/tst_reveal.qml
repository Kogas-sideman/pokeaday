// The rare-day reveal: it shows on a shiny day until you've seen it, any key or click closes it,
// and it comes back if a new shiny day starts while the app is open.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Reveal"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }

    function init() {
        Dex.today()                         // other tests may have gone elsewhere
    }

    function cleanup() {
        Dex.pretendRevealForTests(false)
    }

    function test_showsWhenPending() {
        Dex.pretendRevealForTests(true)
        const stage = createTemporaryObject(stageMaker, this)
        const reveal = findChild(stage, "reveal")
        verify(reveal.shown)
        compare(reveal.picturePath, Dex.pokemon.forms[Dex.todayForm].pictures.art_s || Dex.pokemon.forms[Dex.todayForm].pictures.art)
        compare(findChild(stage, "revealTitle").text, "A RARE ENCOUNTER!")
    }

    function test_keyCloses() {
        Dex.pretendRevealForTests(true)
        const stage = createTemporaryObject(stageMaker, this)
        const reveal = findChild(stage, "reveal")
        verify(reveal.shown)
        keyClick(Qt.Key_Space)
        verify(!reveal.shown)
        verify(!Dex.revealPending)
        // the key only closed it: nothing else happened, and the highlight is back on the main screen
        verify(!findChild(stage, "searchList").shown)
        verify(findChild(stage, "nameButton").activeFocus)
    }

    // It waits for you: an app left running at midnight still shows it when you come back
    function test_waitsForYou() {
        Dex.pretendRevealForTests(true)
        const stage = createTemporaryObject(stageMaker, this)
        const reveal = findChild(stage, "reveal")
        wait(7000)
        verify(reveal.shown)
        verify(Dex.revealPending)
    }

    function test_clickCloses() {
        Dex.pretendRevealForTests(true)
        const stage = createTemporaryObject(stageMaker, this)
        const reveal = findChild(stage, "reveal")
        mouseClick(reveal, 640, 360)
        verify(!reveal.shown)
        verify(!Dex.revealPending)
    }

    function test_notShownOtherwise() {
        Dex.pretendRevealForTests(false)
        const stage = createTemporaryObject(stageMaker, this)
        verify(!findChild(stage, "reveal").shown)
    }

    function test_newDayWhileRunning() {
        Dex.pretendRevealForTests(false)
        const stage = createTemporaryObject(stageMaker, this)
        const reveal = findChild(stage, "reveal")
        verify(!reveal.shown)
        Dex.pretendRevealForTests(true)
        verify(reveal.shown)
        keyClick(Qt.Key_Escape)
        verify(!reveal.shown)
    }

    function test_ribbonOnTodaysShiny() {
        const stage = createTemporaryObject(stageMaker, this)
        const ribbon = findChild(stage, "ribbon")
        Dex.today()
        compare(ribbon.visible, Dex.shinyDay)
        Dex.goTo(Dex.todayId === 1 ? 2 : 1)
        verify(!ribbon.visible)
    }
}
