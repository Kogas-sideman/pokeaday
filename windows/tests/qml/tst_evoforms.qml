// EVO and FORMS: choosing an evolution goes to it, choosing a form stays on FORMS,
// one-form Pokemon say so, and long lists can be gone through with the keys.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "EvoForms"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var tabs

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        tabs = findChild(stage, "pageTabs")
        stage.forceActiveFocus()
    }

    function test_brief() {
        const b = Dex.brief(5)
        compare(b.name, "Charmeleon")
        compare(b.types, ["fire"])
        verify(b.art.endsWith("5.png"))
    }

    function test_evoGoes() {
        Dex.goTo(4)
        tabs.current = 2
        const page = findChild(stage, "evoPage")
        compare(page.count, 3)
        page.activate(2)
        compare(Dex.id, 6)
        compare(tabs.current, 2)
    }

    function test_formStays() {
        Dex.goTo(6)
        tabs.current = 3
        const page = findChild(stage, "formsPage")
        page.activate(1)
        compare(Dex.form, 1)
        compare(tabs.current, 3)
        compare(findChild(stage, "nameText").text, "CHARIZARD")
    }

    function test_noForms() {
        Dex.goTo(10)                                // Caterpie
        tabs.current = 3
        verify(findChild(stage, "noForms").visible)
        Dex.goTo(151)                               // Mew doesn't evolve
        tabs.current = 2
        verify(findChild(stage, "noEvolutions").visible)
    }

    function test_longLists() {
        Dex.goTo(133)                               // Eevee: 9 in the family
        tabs.current = 2
        const evo = findChild(stage, "evoList")
        evo.forceActiveFocus()
        for (let i = 0; i < evo.count; i++) keyClick(Qt.Key_Down)
        compare(evo.currentIndex, evo.count - 1)
        verify(evo.currentItem.y + evo.currentItem.height <= evo.contentY + evo.height + 1, "last one not scrolled into view")
        keyClick(Qt.Key_Return)
        compare(Dex.id, 700)                        // Sylveon is last

        Dex.goTo(869)                               // Alcremie: 63 forms
        tabs.current = 3
        const grid = findChild(stage, "formsGrid")
        grid.forceActiveFocus()
        for (let i = 0; i < 30; i++) keyClick(Qt.Key_Down)
        compare(grid.currentIndex, grid.count - 1 - (grid.count - 1) % 3)
        verify(grid.currentItem.y + grid.currentItem.height <= grid.contentY + grid.height + 1, "not scrolled into view")
        keyClick(Qt.Key_Return)
        compare(Dex.form, grid.currentIndex)
        compare(tabs.current, 3)
    }
}
