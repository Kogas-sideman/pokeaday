// Habitats: LIVES IN on the DEX page, the biome page with everyone who lives there, jumping between
// biomes, going to a Pokemon, Esc, the biggest biome with the keys, and the 17 painted scenes.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Biome"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    Component { id: sceneMaker; BiomeScene { width: 500; height: 100 } }
    property var stage
    property var page

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        page = findChild(stage, "biomePage")
        stage.forceActiveFocus()
    }
    function biomeName(id) { return Dex.biomes.find(b => b.id === id).name }
    function indexOfKey(key) {
        const grid = findChild(page, "biomeGrid")
        for (let i = 0; i < grid.count; i++) if (grid.model[i].key === key) return i
        return -1
    }

    function test_livesInLinks() {
        Dex.goTo(25)
        wait(50)
        const first = findChild(stage, "livesIn0")
        verify(first.visible)
        compare(first.text, biomeName(Dex.livesHere[0]) + "  ›")
        compare(findChild(stage, "livesIn1").visible, Dex.livesHere.length > 1)
        first.activated()
        verify(page.shown)
        compare(page.biome, Dex.livesHere[0])
        compare(findChild(page, "biomeName").text, biomeName(Dex.livesHere[0]).toUpperCase())
    }

    function test_livesInClick() {
        Dex.goTo(984)
        wait(50)
        const chip = findChild(stage, "livesIn0")
        mouseClick(chip)
        tryVerify(() => page.shown)
        compare(page.biome, "area-zero")
    }

    function test_unknownShowsQuestionMarks() {
        Dex.goTo(150)                               // Mewtwo
        wait(50)
        compare(findChild(stage, "livesIn0").text, "???  ›")
        verify(!findChild(stage, "livesIn1").visible)
    }

    function test_paradoxInAreaZero() {
        Dex.goTo(984)                               // Great Tusk: a Paradox Pokemon
        wait(50)
        compare(findChild(stage, "livesIn0").text, "Area Zero  ›")
        verify(!findChild(stage, "livesIn1").visible)
        Dex.goTo(144)                               // Articuno stays ???
        wait(50)
        compare(findChild(stage, "livesIn0").text, "???  ›")
    }

    function test_chipsFit() {
        page.open("grassland")
        const grid = findChild(page, "biomeGrid")
        for (const b of Dex.biomes) {
            const chip = findChild(page, "biomeChip_" + b.id)
            const at = chip.mapToItem(page, 0, 0)
            verify(at.x >= 0 && at.x + chip.width <= page.width, b.id + " runs off the side")
            verify(at.y + chip.height <= grid.y, b.id + " sits on the Pokemon grid")
            const label = findChild(chip, "chipLabel")
            verify(label.contentWidth <= chip.width - 12, b.id + "'s name is too wide for its chip")
        }
    }

    function test_everyoneListed() {
        page.open("cave")
        compare(findChild(page, "biomeGrid").count, Dex.livesIn("cave").length)
        const seen = Dex.livesIn("cave").filter(p => Tracker.seen(p.id)).length
        compare(findChild(page, "biomeCount").text,
                Dex.livesIn("cave").length + " Pokémon live here · you've seen " + seen)
    }

    function test_seenMarked() {
        Dex.goTo(Dex.todayId)
        verify(Tracker.seen(Dex.todayId))
        page.open(Dex.livesHere[0])
        const grid = findChild(page, "biomeGrid")
        const i = grid.model.findIndex(p => p.id === Dex.todayId)
        verify(i >= 0)
        grid.positionViewAtIndex(i, GridView.Contain)
        wait(20)
        verify(grid.itemAtIndex(i).seen)
        const unseen = grid.model.findIndex(p => !Tracker.seen(p.id))
        if (unseen >= 0) {
            grid.positionViewAtIndex(unseen, GridView.Contain)
            wait(20)
            verify(!grid.itemAtIndex(unseen).seen)
        }
    }

    function test_chipsJump() {
        page.open("cave")
        findChild(page, "biomeChip_forest").activated()
        compare(page.biome, "forest")
        compare(findChild(page, "biomeGrid").count, Dex.livesIn("forest").length)
        verify(findChild(page, "biomeChip_forest").chosen)
        verify(!findChild(page, "biomeChip_cave").chosen)
    }

    function test_choosingGoes() {
        page.open("snow")
        const grid = findChild(page, "biomeGrid")
        const i = indexOfKey(10103)                 // Alolan Vulpix
        verify(i >= 0)
        grid.forceActiveFocus()
        grid.currentIndex = i
        keyClick(Qt.Key_Return)
        verify(!page.shown)
        compare(Dex.id, 37)
        compare(Dex.pokemon.forms[Dex.form].key, 10103)
    }

    function test_headerButton() {
        Dex.goTo(41)
        findChild(stage, "biomeButton").activated()
        verify(page.shown)
        compare(page.biome, "cave")
    }

    function test_escOrder() {
        const list = findChild(stage, "searchList")
        list.open("")
        page.open("sea")
        keyClick(Qt.Key_Escape)
        verify(!page.shown)
        verify(list.shown)
        keyClick(Qt.Key_Escape)
        verify(!list.shown)
    }

    // Review Focus 3: the keys reach the last Pokemon in the biggest biome
    function test_bigBiomeScrolls() {
        let biggest = "", most = 0
        for (const b of Dex.biomes) {
            const n = Dex.livesIn(b.id).length
            if (n > most) { most = n; biggest = b.id }
        }
        page.open(biggest)
        const grid = findChild(page, "biomeGrid")
        grid.forceActiveFocus()
        grid.currentIndex = 0
        for (let i = 0; i < most; i++) {
            keyClick(Qt.Key_Down)
            if (grid.currentIndex >= most - grid.columns) break
        }
        keyClick(Qt.Key_End)
        compare(grid.currentIndex, most - 1)
        wait(50)
        const item = grid.itemAtIndex(most - 1)
        verify(item !== null)
        const top = item.mapToItem(grid, 0, 0).y
        verify(top >= -1 && top + item.height <= grid.height + 1, "the last one isn't on screen")
    }

    function test_reachEverything() {
        page.open("forest")
        const start = stage.currentFocusable()
        const seen = new Set([start])
        const queue = [start]
        while (queue.length) {
            const item = queue.shift()
            for (const d of ["left", "right", "up", "down"]) {
                const next = stage.neighbor(item, d)
                if (next && !seen.has(next)) { seen.add(next); queue.push(next) }
            }
        }
        const names = Array.from(seen).map(i => i.objectName)
        for (const wanted of ["closeBiomeButton", "biomeGrid", "biomeChip_grassland", "biomeChip_unknown", "biomeChip_sky"])
            verify(names.includes(wanted), wanted + " can't be reached: " + names)
        for (const item of seen) {
            item.forceActiveFocus()
            verify(item.highlighted === true, item.objectName + " has no highlight")
        }
    }

    function test_sceneForEach() {
        compare(Dex.biomes.length, 17)
        const skies = new Set()
        for (const b of Dex.biomes) {
            const scene = createTemporaryObject(sceneMaker, this, { biome: b.id })
            verify(scene.known, b.id + " has no scene")
            verify(scene.layerCount >= 2, b.id + " is too plain")
            skies.add(String(scene.skyTop) + String(scene.skyBottom))
        }
        compare(skies.size, 17)
    }
}
