// ANATOMY: the size chart with the average line, the body, gender, egg groups, hatching, growth and catch
// rate, including the odd ones (legendaries, Ditto, genderless, all male), and the six tabs fitting.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Anatomy"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var page

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        findChild(stage, "pageTabs").current = 4
        page = findChild(stage, "anatomyPage")
        wait(50)
    }
    function text(name) { return findChild(page, name).text }

    function test_bulbasaur() {
        Dex.goTo(1)
        verify(page.visible)
        compare(text("averageText"), "AVERAGE  0.7 m (2'4\") · 6.9 kg (15.2 lb)")
        compare(text("bodyText"), "Quadruped · Green")
        compare(findChild(page, "genderBar").femalePercent, 12.5)
        verify(findChild(page, "genderBar").visible)
        compare(text("genderText"), "87.5% ♂ · 12.5% ♀")
        compare(text("eggGroup0"), "Monster")
        compare(text("eggGroup1"), "Grass")
        compare(text("hatchText"), "20 egg cycles · about 5,140 steps")
        compare(text("growthText"), "Medium Slow · Lv. 100: 1,059,860 exp")
        compare(text("catchText"), "45 / 255 · Hard to catch")
    }

    function test_genderless() {
        Dex.goTo(81)                                // Magnemite
        verify(!findChild(page, "genderBar").visible)
        compare(text("genderText"), "No gender")
    }

    function test_allMale() {
        Dex.goTo(128)                               // Tauros
        compare(findChild(page, "genderBar").femalePercent, 0)
        compare(text("genderText"), "100% ♂")
    }

    function test_undiscovered() {
        Dex.goTo(150)                               // Mewtwo
        compare(text("eggGroup0"), "Undiscovered")
        compare(text("hatchText"), "Can't breed")
        Dex.goTo(172)                               // Pichu: a baby, which hatches but can't breed
        compare(text("hatchText"), "Can't breed · 2,570 steps to hatch")
    }

    function test_onlyBabiesHatch() {
        Dex.goTo(31)                                // Nidoqueen: can't breed, and isn't a baby
        compare(text("hatchText"), "Can't breed")
        Dex.goTo(793)                               // Nihilego: an Ultra Beast, not a baby
        compare(text("hatchText"), "Can't breed")
    }

    function test_ditto() {
        Dex.goTo(132)
        compare(text("hatchText"), "Any partner · almost every Pokémon")
    }

    function test_averageFollowsForm() {
        Dex.goTo(6)
        const plain = text("averageText")
        Dex.chooseForm(1)                           // Mega Charizard X: bigger
        verify(text("averageText") !== plain)
        compare(text("averageText"), "AVERAGE  1.7 m (5'7\") · 110.5 kg (243.6 lb)")
    }

    function test_noBodyData() {
        // Review Focus 1: missing data shows a dash, never "undefined"
        const body = findChild(page, "bodyText")
        body.parts = ["", "Green"]
        compare(text("bodyText"), "Green")
        body.parts = ["", ""]
        compare(text("bodyText"), "—")
        body.parts = Qt.binding(() => body.defaultParts)
    }

    function test_noWordsCutOff() {
        for (const id of [1, 150, 132, 81, 128, 1025, 774]) {
            Dex.goTo(id)
            wait(20)
            for (const name of ["bodyText", "genderText", "hatchText", "growthText", "catchText"]) {
                const t = findChild(page, name)
                verify(t.contentWidth <= t.width + 0.5, name + " too wide for #" + id + ": " + t.text)
            }
        }
    }

    // Review Focus 4: six tabs, none squeezed
    function test_tabsFit() {
        const tabs = findChild(stage, "pageTabs")
        compare(tabs.names, ["DEX", "STATS", "EVO", "FORMS", "ANATOMY", "MORE"])
        for (let i = 0; i < 6; i++) {
            const tab = findChild(stage, "tab" + i)
            const label = findChild(tab, "tabLabel")
            verify(label.contentWidth < tab.width - 8, tabs.names[i] + " doesn't fit")
        }
    }

    function test_sizeScales() {
        const chart = findChild(page, "sizeChart")
        Dex.goTo(321)                               // Wailord: 14.5 m
        verify(chart.pokemonHeight > chart.personHeight)
        Dex.goTo(595)                               // Joltik: 0.1 m
        verify(chart.pokemonHeight < chart.personHeight)
        compare(chart.personLabel, "5'7\"")
        compare(chart.pokemonLabel, "0'4\" / 0.1 m")
    }
}
