// Getting around with only arrows, Enter and Esc (a keyboard or a TV remote), and the settings menu.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Navigation"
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
        Dex.goTo(6)                                 // Charizard has forms, trainers and anime
    }

    // Everything you can get to from "start" using only the arrow keys
    function reach(start) {
        const seen = new Set([start])
        const queue = [start]
        while (queue.length) {
            const item = queue.shift()
            for (const direction of ["left", "right", "up", "down"]) {
                const next = stage.neighbor(item, direction)
                if (next && !seen.has(next)) { seen.add(next); queue.push(next) }
            }
        }
        return seen
    }
    function names(items) { return Array.from(items).map(i => i.objectName) }

    function test_startsOnTheName() {
        compare(stage.currentFocusable().objectName, "nameButton")
    }

    function test_reachEverything() {
        const name = findChild(stage, "nameButton")
        const always = ["tab0", "tab1", "tab2", "tab3", "tab4", "tab5", "biomeButton", "cardButton", "trackerButton", "settingsButton", "closeButton",
                        "randomButton", "todayButton", "shinySwitch", "previousButton", "nextButton", "cryButton"]
        const perPage = [["entryPrevious", "entryNext", "livesIn0"], [], ["evoList"], ["formsGrid"], [], ["moreTab0", "moreTab1"]]
        for (let page = 0; page < 6; page++) {
            tabs.current = page
            wait(50)                                // one frame, for the new page to be laid out
            const found = reach(name)
            for (const wanted of always.concat(perPage[page]))
                verify(names(found).includes(wanted), wanted + " can't be reached on page " + page + ": " + names(found))
            for (const item of found)
                verify(reach(item).has(name), "can't get back to the name from " + item.objectName)
        }
        tabs.current = 5
        findChild(stage, "morePage").view = 0
        wait(50)
        verify(names(reach(name)).includes("trainerList"))
        findChild(stage, "morePage").view = 1
        wait(50)
        verify(names(reach(name)).includes("animeList"))
    }

    function test_arrowsMoveTheHighlight() {
        compare(stage.currentFocusable().objectName, "nameButton")
        keyClick(Qt.Key_Up)
        verify(["biomeButton", "cardButton", "trackerButton", "settingsButton", "closeButton"].includes(stage.currentFocusable().objectName)
               || stage.currentFocusable().objectName.startsWith("tab"), stage.currentFocusable().objectName)
        keyClick(Qt.Key_Escape)                     // back to the tabs
        verify(stage.currentFocusable().objectName.startsWith("tab"))
    }

    function test_nameArrowsChangePokemon() {
        keyClick(Qt.Key_Right)
        compare(Dex.id, 7)
        keyClick(Qt.Key_Left)
        compare(Dex.id, 6)
    }

    function test_entryButtons() {
        tabs.current = 0
        const page = findChild(stage, "dexPage")
        findChild(stage, "entryNext").forceActiveFocus()
        keyClick(Qt.Key_Return)
        compare(page.counter, "2 / " + Dex.entries.length)
    }

    function test_backCloses() {
        const tracker = findChild(stage, "trackerView")
        const search = findChild(stage, "searchList")
        const menu = findChild(stage, "settingsMenu")
        const card = findChild(stage, "trainerCard")
        tracker.open(); search.open(""); card.open(); menu.open()
        keyClick(Qt.Key_Escape)
        verify(!menu.shown && card.shown && search.shown && tracker.shown)
        keyClick(Qt.Key_Escape)
        verify(!card.shown && search.shown && tracker.shown)
        keyClick(Qt.Key_Escape)
        verify(!search.shown && tracker.shown)
        keyClick(Qt.Key_Escape)
        verify(!tracker.shown)
    }

    function test_settingsApply() {
        const menu = findChild(stage, "settingsMenu")
        findChild(stage, "settingsButton").activated()
        verify(menu.shown)
        const press = name => { const item = findChild(menu, name); verify(item !== null, name); item.activated() }
        press("region_Johto");      compare(Settings.region, "Johto")
        press("region_All");        compare(Settings.region, "")
        press("style_2");           compare(Settings.artStyle, 2)
        press("style_0");           compare(Settings.artStyle, 0)
        press("sprites_still");     compare(Settings.movingSprites, false)
        press("sprites_moving");    compare(Settings.movingSprites, true)
        press("cries_off");         compare(Settings.criesOn, false)
        press("cries_on");          compare(Settings.criesOn, true)
        const volume = Settings.cryVolume
        press("volumeUp");          fuzzyCompare(Settings.cryVolume, Math.min(1, volume + 0.1), 0.001)
        press("volumeDown");        fuzzyCompare(Settings.cryVolume, volume, 0.001)
        press("cryKind_old");       compare(Settings.oldCries, true)
        press("cryKind_new");       compare(Settings.oldCries, false)
        press("window_1");          compare(Settings.windowMode, 1)
        press("window_0");          compare(Settings.windowMode, 0)
        press("onTop_on");          compare(Settings.alwaysOnTop, true)
        press("onTop_off");         compare(Settings.alwaysOnTop, false)
        keyClick(Qt.Key_Escape)
        verify(!menu.shown)
    }

    function test_menuByKeys() {
        findChild(stage, "settingsButton").activated()
        const menu = findChild(stage, "settingsMenu")
        verify(menu.contains(menu.mapFromItem(stage.currentFocusable(), 0, 0)))     // the highlight is in the menu
        const start = stage.currentFocusable()
        keyClick(Qt.Key_Down)
        verify(stage.currentFocusable() !== start)
        verify(menu.contains(menu.mapFromItem(stage.currentFocusable(), 0, 0)))     // and stays there
    }

    function test_focusVisible() {
        for (let page = 0; page < 5; page++) {
            tabs.current = page
            wait(50)
            for (const item of reach(findChild(stage, "nameButton"))) {
                item.forceActiveFocus()
                verify(item.highlighted === true, item.objectName + " has no highlight")
            }
        }
    }
}
