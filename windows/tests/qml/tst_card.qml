// The trainer card and Trophy Case: opening it, what it shows, editing your name and sprite, and Esc.
import QtQuick
import QtTest
import Pokedex

TestCase {
    name: "Card"
    visible: true
    width: 1280
    height: 720
    when: windowShown

    Component { id: stageMaker; Stage {} }
    property var stage
    property var card

    function init() {
        stage = createTemporaryObject(stageMaker, this)
        card = findChild(stage, "trainerCard")
        stage.forceActiveFocus()
    }

    function test_opensFromHeader() {
        verify(!card.shown)
        findChild(stage, "cardButton").activated()
        verify(card.shown)
        verify(card.contains(card.mapFromItem(stage.currentFocusable(), 0, 0)))     // the highlight is on the card
    }

    function test_opensFromSettings() {
        findChild(stage, "settingsButton").activated()
        findChild(stage, "trainerCardButton").activated()
        verify(!findChild(stage, "settingsMenu").shown)
        verify(card.shown)
    }

    function test_showsTheTrainer() {
        card.open()
        compare(findChild(card, "cardId").text, Trainer.idText)
        compare(findChild(card, "cardStarted").text, Qt.formatDate(Trainer.startDate, "MMM d, yyyy"))
        compare(findChild(card, "cardDex").text, Tracker.seenCount + " / 1025")
        compare(findChild(card, "cardForms").text, Tracker.formsSeenCount + " / 485")
        compare(findChild(card, "cardShinies").text, "" + Tracker.shinyCount)
    }

    function test_ballsMatchAchievements() {
        card.open()
        const list = Tracker.achievements
        compare(list.length, 11)
        for (let i = 0; i < list.length; i++) {
            const slot = findChild(card, "ball_" + i)
            verify(slot !== null, "ball_" + i)
            compare(slot.earned, list[i].earned)
            compare(slot.ball, list[i].ball)
        }
        verify(findChild(card, "nextBall").text !== "")
    }

    function test_nameEdits() {
        card.open()
        Trainer.name = ""
        const box = findChild(card, "nameBox")
        box.forceActiveFocus()
        keyClick("C")
        keyClick("j")
        compare(Trainer.name, "Cj")
        compare(findChild(card, "nameField").text, "Cj")
        Trainer.name = ""
    }

    function test_spriteArrows() {
        card.open()
        Trainer.sprite = 0
        findChild(card, "spriteNext").activated()
        compare(Trainer.sprite, 1)
        findChild(card, "spritePrevious").activated()
        findChild(card, "spritePrevious").activated()
        compare(Trainer.sprite, 9)                  // wraps round
        findChild(card, "outfit_3").activated()
        compare(Trainer.outfit, 3)
        Trainer.sprite = 0
        Trainer.outfit = 0
    }

    // Your own picture fills the whole cut-out (cropped to fit), instead of the sprite
    function test_pictureFillsTheBox() {
        card.open()
        compare(Trainer.importSprite(testPictureUrl), "")
        const box = findChild(card, "spriteBox")
        const picture = findChild(card, "cardPicture")
        tryCompare(picture, "status", Image.Ready)
        verify(picture.visible)
        verify(!findChild(card, "cardSprite").visible)
        compare(picture.width, box.width - 8)
        compare(picture.height, box.height - 8)
        compare(picture.fillMode, Image.PreserveAspectCrop)
        verify(findChild(card, "spriteButton").visible)
        Trainer.clearSprite()
        verify(!picture.visible)
        verify(findChild(card, "cardSprite").visible)
    }

    function test_trophyCaseEmpty() {
        card.open()
        findChild(card, "trophyTab").activated()
        wait(50)
        compare(findChild(card, "trophyEmpty").visible, Tracker.shinyCount === 0)
        compare(findChild(card, "trophyGrid").count, Tracker.shinyCount)
    }

    function test_escCloses() {
        card.open()
        keyClick(Qt.Key_Escape)
        verify(!card.shown)
        compare(stage.currentFocusable().objectName, "nameButton")
    }

    function test_reachEverythingOnTheCard() {
        card.open()
        const start = stage.currentFocusable()
        const seen = new Set([start])
        const queue = [start]
        while (queue.length) {
            const item = queue.shift()
            for (const direction of ["left", "right", "up", "down"]) {
                const next = stage.neighbor(item, direction)
                if (next && !seen.has(next)) { seen.add(next); queue.push(next) }
            }
        }
        const names = Array.from(seen).map(i => i.objectName)
        for (const wanted of ["cardTab", "trophyTab", "closeCardButton", "nameBox", "spritePrevious", "spriteNext",
                              "outfit_0", "outfit_5", "importButton"])
            verify(names.includes(wanted), wanted + " can't be reached: " + names)
        for (const item of seen) {
            item.forceActiveFocus()
            verify(item.highlighted === true, item.objectName + " has no highlight")
        }
    }
}
