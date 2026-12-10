// The search list: type anywhere to search, GEN buttons jump, Enter goes, Esc closes.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Search"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var list

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        list = findChild(stage, "searchList")
        stage.forceActiveFocus()
        Dex.goTo(1)
    }

    function test_typeToSearch() {
        verify(!list.shown)
        keyClick("8")
        verify(list.shown)
        keyClick("6")
        keyClick("9")
        compare(list.query, "869")
        keyClick(Qt.Key_Return)
        compare(Dex.id, 869)
        verify(!list.shown)
    }

    function test_arrowsPick() {
        keyClick("c"); keyClick("h"); keyClick("a"); keyClick("r")
        keyClick(Qt.Key_Down)                       // Charmander, then Charmeleon
        keyClick(Qt.Key_Return)
        compare(Dex.id, 5)
    }

    function test_opensOnCurrent() {
        Dex.goTo(150)
        list.open("")
        compare(list.query, "")
        compare(list.currentId, 150)
    }

    function test_genJump() {
        list.open("pika")
        findChild(stage, "gen2").activated()
        compare(list.query, "")
        compare(list.currentId, 152)
    }

    function test_escCloses() {
        list.open("")
        keyClick(Qt.Key_Escape)
        verify(!list.shown)
        verify(stage.activeFocus)
    }

    function test_nothingFound() {
        list.open("zzzz")
        verify(findChild(stage, "nothingFound").visible)
    }
}
