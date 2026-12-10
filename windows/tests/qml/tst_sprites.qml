// The trainer sprites: ten of them (a boy and a girl for each of Gen 1 to 5), well-formed pixel maps,
// outfit colors that work, and an imported picture used instead when there is one.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Sprites"
    visible: true
    width: 400
    height: 400
    when: windowShown

    Component { id: spriteMaker; TrainerSprite { pixel: 2 } }

    function test_tenSprites() {
        const s = createTemporaryObject(spriteMaker, this)
        compare(s.sprites.length, 10)
        const found = {}
        for (const sprite of s.sprites) found[sprite.era + " " + sprite.kind] = true
        for (let gen = 1; gen <= 5; gen++)
            for (const kind of ["boy", "girl"])
                verify(found["Gen " + gen + " " + kind], "Gen " + gen + " " + kind)
        compare(s.outfits.length, 6)
    }

    function test_gridsAreRectangles() {
        const s = createTemporaryObject(spriteMaker, this)
        for (const sprite of s.sprites) {
            compare(sprite.rows.length, sprite.era === "Gen 5" ? 40 : 32, sprite.era + " " + sprite.kind)
            for (const row of sprite.rows) compare(row.length, 24, sprite.era + " " + sprite.kind)
        }
    }

    function test_everyCharHasAColor() {
        const s = createTemporaryObject(spriteMaker, this)
        for (const sprite of s.sprites)
            for (const row of sprite.rows)
                for (const c of row)
                    if (c !== ".") verify(sprite.palette[c] !== undefined, sprite.era + " " + sprite.kind + " '" + c + "'")
    }

    // Gen 1 and Gen 2 stick to four colors, like their handhelds
    function test_oldGensFewColors() {
        const s = createTemporaryObject(spriteMaker, this)
        for (const sprite of s.sprites) {
            if (sprite.era !== "Gen 1" && sprite.era !== "Gen 2") continue
            const colors = {}
            for (const row of sprite.rows)
                for (const c of row)
                    if (c !== ".") colors[sprite.palette[c]] = true
            verify(Object.keys(colors).length <= 4, sprite.era + " " + sprite.kind)
        }
    }

    function test_outfitChangesColor() {
        const s = createTemporaryObject(spriteMaker, this)
        const gen3 = s.sprites.findIndex(sprite => sprite.era === "Gen 3")
        const gen1 = s.sprites.findIndex(sprite => sprite.era === "Gen 1")
        // a pixel that's outfit-colored in the Gen 3 sprite
        const rows = s.sprites[gen3].rows
        let at = null
        for (let y = 0; y < rows.length && !at; y++)
            for (let x = 0; x < 24 && !at; x++)
                if (s.sprites[gen3].palette[rows[y][x]] === "outfit") at = [x, y]
        verify(at !== null)
        verify(!Qt.colorEqual(s.colorAt(gen3, 0, at[0], at[1]), s.colorAt(gen3, 3, at[0], at[1])))
        // Gen 1 looks the same whatever the outfit
        for (let y = 0; y < 32; y++)
            for (let x = 0; x < 24; x++)
                verify(Qt.colorEqual(s.colorAt(gen1, 0, x, y), s.colorAt(gen1, 3, x, y)))
    }

    function test_drawsThePixels() {
        const s = createTemporaryObject(spriteMaker, this, { sprite: 4 })
        compare(s.width, 48)
        compare(s.height, 64)
        verify(s.pixelCount > 100)
        verify(findChild(s, "spriteGrid").visible)
        verify(!findChild(s, "customPicture").visible)
    }

    function test_customPictureWins() {
        const s = createTemporaryObject(spriteMaker, this, { custom: "file:///nowhere/me.png" })
        verify(findChild(s, "customPicture").visible)
        verify(!findChild(s, "spriteGrid").visible)
    }
}
