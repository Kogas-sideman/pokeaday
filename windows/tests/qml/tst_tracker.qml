// The dex tracker: seen Pokemon show their sprite, the count is right, Enter on a seen one goes there.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Tracker"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var view
    property var grid

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        view = findChild(stage, "trackerView")
        grid = findChild(stage, "trackerGrid")
        Dex.today()                                 // today's Pokemon counts as seen
        findChild(stage, "trackerButton").activated()
        verify(view.shown)
    }

    function test_count() {
        compare(findChild(stage, "trackerCount").text, Tracker.seenCount + " / 1025")
        verify(Tracker.seenCount >= 1)
    }

    function test_seenShowsSprite() {
        grid.currentIndex = Dex.todayId - 1
        grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
        const cell = grid.itemAtIndex(Dex.todayId - 1)
        verify(cell.seen)
        verify(cell.picturePath !== "")
        const otherIndex = Dex.todayId === 1 ? 1 : 0
        grid.positionViewAtIndex(otherIndex, GridView.Contain)
        const other = grid.itemAtIndex(otherIndex)
        verify(other !== null)
        verify(Tracker.seen(otherIndex + 1) || !other.seen)
    }

    function test_enterGoes() {
        Dex.goTo(Dex.todayId === 1 ? 2 : 1)
        grid.currentIndex = Dex.todayId - 1
        keyClick(Qt.Key_Return)
        compare(Dex.id, Dex.todayId)
        verify(!view.shown)
    }

    function test_escCloses() {
        keyClick(Qt.Key_Escape)
        verify(!view.shown)
        verify(stage.activeFocus)
    }
}
