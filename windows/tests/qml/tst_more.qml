// MORE: the SIZE, TRAINERS and ANIME views, the size chart's scale, and empty lists.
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
        findChild(stage, "pageTabs").current = 4
        more = findChild(stage, "morePage")
    }

    function test_subTabs() {
        Dex.goTo(6)                                 // Charizard has trainers and anime debuts
        compare(more.view, 0)
        findChild(stage, "moreTab1").activated()
        compare(more.view, 1)
        verify(findChild(stage, "trainerList").visible)
        findChild(stage, "moreTab2").activated()
        compare(more.view, 2)
        verify(findChild(stage, "animeList").visible)
    }

    function test_sizeScales() {
        const chart = findChild(stage, "sizeChart")
        Dex.goTo(321)                               // Wailord: 14.5 m
        verify(chart.pokemonHeight > chart.personHeight)
        Dex.goTo(595)                               // Joltik: 0.1 m
        verify(chart.pokemonHeight < chart.personHeight)
        compare(chart.personLabel, "5'7\"")
        compare(chart.pokemonLabel, "0'4\" / 0.1 m")
    }

    function test_emptyLists() {
        let id = 1
        while (id <= 1025) { Dex.goTo(id); if (Dex.pokemon.trainers.length === 0) break; id++ }
        more.view = 1
        verify(findChild(stage, "noTrainers").visible)
        id = 1
        while (id <= 1025) { Dex.goTo(id); if (Dex.pokemon.debuts.length === 0) break; id++ }
        more.view = 2
        verify(findChild(stage, "noAnime").visible)
        Dex.goTo(6)
        more.view = 1
        verify(!findChild(stage, "noTrainers").visible)
    }
}
