// MORE: the TRAINERS and ANIME views, and empty lists.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "More"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var more

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        findChild(stage, "pageTabs").current = 5
        more = findChild(stage, "morePage")
    }

    function test_subTabs() {
        Dex.goTo(6)                                 // Charizard has trainers and anime debuts
        compare(more.view, 0)
        verify(findChild(stage, "trainerList").visible)
        findChild(stage, "moreTab1").activated()
        compare(more.view, 1)
        verify(findChild(stage, "animeList").visible)
        verify(!findChild(stage, "moreTab2"))       // the size chart moved to ANATOMY
    }

    function test_emptyLists() {
        let id = 1
        while (id <= 1025) { Dex.goTo(id); if (Dex.pokemon.trainers.length === 0) break; id++ }
        more.view = 0
        verify(findChild(stage, "noTrainers").visible)
        id = 1
        while (id <= 1025) { Dex.goTo(id); if (Dex.pokemon.debuts.length === 0) break; id++ }
        more.view = 1
        verify(findChild(stage, "noAnime").visible)
        Dex.goTo(6)
        more.view = 0
        verify(!findChild(stage, "noTrainers").visible)
    }
}
