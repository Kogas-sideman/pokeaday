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

    // Each trainer shows where they're from, and whether they're from the games or the anime
    function test_trainerTags() {
        Dex.goTo(121)                               // Starmie: Misty
        wait(50)
        const list = findChild(stage, "trainerList")
        const misty = Dex.pokemon.trainers.findIndex(t => t.name === "Misty")
        list.positionViewAtIndex(misty, ListView.Contain)
        compare(findChild(list, "trainerTag" + misty).text, "GAME")
        compare(findChild(list, "trainerRole" + misty).text, "Kanto · Cerulean Gym Leader")
        Dex.goTo(25)                                // Pikachu: Ash
        wait(50)
        const ash = Dex.pokemon.trainers.findIndex(t => t.name === "Ash")
        list.positionViewAtIndex(ash, ListView.Contain)
        compare(findChild(list, "trainerTag" + ash).text, "ANIME")
        compare(findChild(list, "trainerRole" + ash).text, "Anime hero")
        const red = Dex.pokemon.trainers.findIndex(t => t.name === "Red")
        list.positionViewAtIndex(red, ListView.Contain)
        compare(findChild(list, "trainerRole" + red).text, "Kanto Champion")     // not "Kanto · Kanto Champion"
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
