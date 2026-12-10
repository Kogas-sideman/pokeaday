// TrainerSprite.qml - draws one of the trainer sprites (from TrainerSprites.js) in the outfit color
// you picked, one square per pixel, or your imported picture instead if you have one.
import QtQuick
import Pokedex
import "TrainerSprites.js" as Data

Item {
    id: root

    property int sprite: Trainer.sprite
    property int outfit: Trainer.outfit
    property real pixel: 4                  // how big each pixel is
    property url custom: Trainer.customSprite

    readonly property var sprites: Data.sprites
    readonly property var outfits: Data.outfits
    readonly property var current: sprites[Math.max(0, Math.min(sprites.length - 1, sprite))]
    readonly property bool usingPicture: custom.toString() !== ""

    width: 24 * pixel
    height: current.rows.length * pixel

    // The color of a palette entry, with the outfit color filled in
    function colorFor(spriteIndex, outfitIndex, ch) {
        const value = sprites[spriteIndex].palette[ch]
        const pair = outfits[Math.max(0, Math.min(outfits.length - 1, outfitIndex))]
        if (value === "outfit") return pair[0]
        if (value === "outfitDark") return pair[1]
        return value
    }

    function colorAt(spriteIndex, outfitIndex, x, y) {
        const ch = sprites[spriteIndex].rows[y][x]
        return ch === "." ? "transparent" : colorFor(spriteIndex, outfitIndex, ch)
    }

    // Every pixel that isn't see-through: {x, y, color}
    readonly property var cells: {
        const list = []
        const index = sprites.indexOf(current)
        const rows = current.rows
        for (let y = 0; y < rows.length; y++)
            for (let x = 0; x < rows[y].length; x++)
                if (rows[y][x] !== ".") list.push({ x: x, y: y, color: colorFor(index, outfit, rows[y][x]) })
        return list
    }
    readonly property int pixelCount: cells.length

    Item {
        objectName: "spriteGrid"
        anchors.fill: parent
        visible: !root.usingPicture
        Repeater {
            model: root.usingPicture ? [] : root.cells
            Rectangle {
                x: modelData.x * root.pixel
                y: modelData.y * root.pixel
                width: root.pixel
                height: root.pixel
                color: modelData.color
                antialiasing: false
            }
        }
    }

    // Your own picture: grown by whole numbers so its pixels stay square, or shrunk smoothly if it's big
    Image {
        objectName: "customPicture"
        visible: root.usingPicture
        anchors.centerIn: parent
        source: root.custom
        readonly property real fit: Math.min(root.width / Math.max(1, implicitWidth), root.height / Math.max(1, implicitHeight))
        readonly property real grow: fit >= 1 ? Math.floor(fit) : fit
        width: implicitWidth * grow
        height: implicitHeight * grow
        smooth: grow < 1
        mipmap: grow < 1
    }
}
