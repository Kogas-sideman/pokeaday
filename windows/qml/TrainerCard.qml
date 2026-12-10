// TrainerCard.qml - your trainer card: your sprite (or your own picture), name, ID, the day you started,
// how many Pokemon and forms you've had, and a Poke Ball for each milestone. The TROPHY CASE tab lists
// every shiny you've had. Opened from the card button at the top, or from the settings.
import QtQuick
import QtQuick.Dialogs
import Pokedex

FocusScope {
    id: card
    objectName: "trainerCard"

    property bool shown: false
    property int view: 0                    // 0 the card, 1 the Trophy Case
    property string importError: ""
    signal closed()

    function open() {
        shown = true
        view = 0
        importError = ""
        nameField.text = Trainer.name
        cardTab.forceActiveFocus()
    }
    function close() {
        shown = false
        closed()
    }
    function focusFirst() { (view === 0 ? cardTab : trophyTab).forceActiveFocus() }

    readonly property bool hasPicture: Trainer.customSprite.toString() !== ""
    readonly property var outfitPair: sprite.outfits[Trainer.outfit] || sprite.outfits[0]
    readonly property color outfitColor: outfitPair[0]

    visible: shown
    Rectangle { anchors.fill: parent; color: Theme.bg }
    MouseArea { anchors.fill: parent }            // nothing underneath can be clicked while it's open

    // ===================== TOP =====================
    Rectangle {
        id: top
        width: parent.width; height: 56
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }
        Icon { x: 22; y: 15; width: 26; height: 26; name: "card"; color: Theme.accent }
        Text {
            x: 62; height: 56; verticalAlignment: Text.AlignVCenter
            text: "TRAINER"; color: Theme.accent
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 4.5 }
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 4
            spacing: 10
            OptionChip { id: cardTab; objectName: "cardTab"; text: "CARD"; chosen: card.view === 0; onActivated: card.view = 0 }
            OptionChip { id: trophyTab; objectName: "trophyTab"; text: "TROPHY CASE"; chosen: card.view === 1; onActivated: card.view = 1 }
        }
        IconButton {
            objectName: "closeCardButton"
            anchors.right: parent.right; anchors.rightMargin: 8; y: 8
            icon: "close"
            onActivated: card.close()
        }
    }

    // ===================== THE CARD =====================
    Rectangle {
        id: panel
        visible: card.view === 0
        x: 40; y: 80; width: 1200; height: 616
        radius: 18
        color: Theme.surface
        border.width: 1; border.color: Theme.line

        // A band in your outfit color across the top
        Rectangle {
            width: parent.width; height: 60; radius: 18
            color: Theme.mix(Theme.surface, card.outfitColor, 0.45)
            Rectangle { width: parent.width; height: 18; anchors.bottom: parent.bottom; color: parent.color }
        }
        Text {
            x: 32; height: 60; verticalAlignment: Text.AlignVCenter
            text: "POKÉ-A-DAY TRAINER CARD"; color: Theme.text
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.ExtraBold; letterSpacing: 3 }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 32
            height: 60; spacing: 12
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "IDNo."; color: Theme.soft
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
            }
            Text {
                objectName: "cardId"
                anchors.verticalCenter: parent.verticalCenter
                text: Trainer.idText; color: Theme.text
                font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold; letterSpacing: 2 }
            }
        }

        // ----- your sprite -----
        Rectangle {
            id: spriteBox
            objectName: "spriteBox"
            x: 32; y: 80; width: 320; height: 320
            radius: 12
            color: Theme.bg
            border.width: 1; border.color: Theme.line
            TrainerSprite {
                id: sprite
                objectName: "cardSprite"
                anchors.centerIn: parent
                pixel: sprite.current.rows.length > 32 ? 7 : 9
                custom: ""                      // your own picture goes in the box below instead
                visible: !card.hasPicture
            }
            // Your own picture fills the whole box, cropped from the middle to fit. The 4 pixels round the
            // edge keep its square corners inside the box's rounded ones.
            Image {
                objectName: "cardPicture"
                anchors.fill: parent
                anchors.margins: 4
                visible: card.hasPicture
                source: Trainer.customSprite
                fillMode: Image.PreserveAspectCrop
                clip: true
                // Small pictures are probably pixel art: grown with sharp pixels. Bigger ones are smoothed.
                smooth: Math.min(implicitWidth, implicitHeight) >= width / 2
                mipmap: smooth
            }
        }
        Row {
            x: 32; y: 412; spacing: 8
            IconButton {
                objectName: "spritePrevious"; icon: "left"
                onActivated: { Trainer.clearSprite(); Trainer.sprite = (Trainer.sprite + 9) % 10 }
            }
            Text {
                width: 224; height: 40
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                text: card.hasPicture ? "YOUR PICTURE" : (sprite.current.era + " · " + sprite.current.kind).toUpperCase()
                color: Theme.soft
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
            }
            IconButton {
                objectName: "spriteNext"; icon: "right"
                onActivated: { Trainer.clearSprite(); Trainer.sprite = (Trainer.sprite + 1) % 10 }
            }
        }
        Row {
            x: 32; y: 464; spacing: 8
            Repeater {
                model: sprite.outfits
                FocusScope {
                    id: swatch
                    objectName: "outfit_" + index
                    width: 46; height: 40
                    activeFocusOnTab: true
                    readonly property bool highlighted: activeFocus
                    signal activated()
                    onActivated: Trainer.outfit = index
                    Rectangle {
                        anchors.fill: parent; radius: 8
                        color: modelData[0]
                        border.width: swatch.activeFocus ? 3 : Trainer.outfit === index ? 3 : 1
                        border.color: swatch.activeFocus ? Theme.accent : Trainer.outfit === index ? Theme.text : Theme.line
                    }
                    MouseArea { anchors.fill: parent; onClicked: swatch.activated() }
                    Keys.onReturnPressed: swatch.activated()
                    Keys.onEnterPressed: swatch.activated()
                    Keys.onSpacePressed: swatch.activated()
                }
            }
        }
        Row {
            x: 32; y: 520; spacing: 10
            OptionChip { objectName: "importButton"; text: "IMPORT PICTURE"; onActivated: picker.open() }
            OptionChip {
                objectName: "spriteButton"; text: "USE A SPRITE"
                visible: card.hasPicture
                onActivated: Trainer.clearSprite()
            }
        }
        Text {
            objectName: "importError"
            x: 32; y: 576; width: 600
            text: card.importError; color: Theme.accent
            font { family: Theme.fontFamily; pixelSize: 15; weight: Font.Bold }
        }

        // ----- about you -----
        Item {
            x: 392; y: 80; width: 776; height: 520

            Text {
                text: "NAME"; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
            }
            FocusScope {
                id: nameBox
                objectName: "nameBox"
                y: 28; width: 420; height: 52
                activeFocusOnTab: true
                readonly property bool highlighted: activeFocus
                onActiveFocusChanged: if (activeFocus) nameField.forceActiveFocus()
                Rectangle {
                    anchors.fill: parent; radius: 10
                    color: Theme.bg
                    border.width: nameBox.activeFocus ? 2 : 1
                    border.color: nameBox.activeFocus ? Theme.accent : Theme.line
                }
                TextInput {
                    id: nameField
                    objectName: "nameField"
                    x: 16; width: parent.width - 32; height: parent.height
                    verticalAlignment: TextInput.AlignVCenter
                    focus: true
                    maximumLength: 12
                    color: Theme.text
                    selectionColor: Theme.accent
                    clip: true
                    font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold; letterSpacing: 1 }
                    onTextEdited: Trainer.name = text
                    onEditingFinished: text = Trainer.name
                }
                Text {
                    x: 16; height: parent.height; verticalAlignment: Text.AlignVCenter
                    visible: nameField.text === "" && !nameBox.activeFocus
                    text: "Type your name"; color: Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.body }
                }
                MouseArea { anchors.fill: parent; onClicked: nameBox.forceActiveFocus() }
                // Backspace in an empty name shouldn't close the card
                Keys.onPressed: (event) => { if (event.key === Qt.Key_Backspace) event.accepted = true }
            }

            // Four facts, two by two
            Grid {
                y: 104; columns: 2; columnSpacing: 24; rowSpacing: 14
                Repeater {
                    model: [["STARTED", "cardStarted", Qt.formatDate(Trainer.startDate, "MMM d, yyyy")],
                            ["POKÉDEX", "cardDex", Tracker.seenCount + " / 1025"],
                            ["FORMS", "cardForms", Tracker.formsSeenCount + " / 485"],
                            ["SHINIES", "cardShinies", "" + Tracker.shinyCount]]
                    Rectangle {
                        width: 376; height: 56; radius: 10
                        color: Theme.panel
                        Text {
                            x: 16; height: parent.height; verticalAlignment: Text.AlignVCenter
                            text: modelData[0]; color: Theme.dim
                            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
                        }
                        Text {
                            objectName: modelData[1]
                            anchors.right: parent.right; anchors.rightMargin: 16
                            height: parent.height; verticalAlignment: Text.AlignVCenter
                            text: modelData[2]; color: Theme.text
                            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.ExtraBold }
                        }
                    }
                }
            }

            // ----- the Poke Balls -----
            Text {
                y: 262; text: "POKÉ BALLS"; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
            }
            Row {
                y: 292; spacing: 7
                Repeater {
                    model: Tracker.achievements
                    Rectangle {
                        objectName: "ball_" + index
                        readonly property bool earned: modelData.earned
                        readonly property string ball: modelData.ball
                        readonly property url icon: Pictures.revision >= 0 && earned ? Pictures.itemUrl(ball) : ""
                        width: 64; height: 64; radius: 12
                        color: earned ? Theme.mix(Theme.panel, Theme.gold, 0.14) : Theme.panel
                        border.width: 1; border.color: earned ? Theme.gold : Theme.line
                        Image {
                            anchors.centerIn: parent
                            visible: parent.earned && status === Image.Ready
                            source: parent.icon
                            width: 60; height: 60          // the icons are 30 x 30: twice the size, still sharp
                            smooth: false
                        }
                        // not earned yet, or still downloading: a ring with the goal in it
                        Rectangle {
                            anchors.centerIn: parent
                            visible: !parent.earned || parent.icon.toString() === ""
                            width: 44; height: 44; radius: 22
                            color: "transparent"
                            border.width: 2; border.color: parent.earned ? Theme.gold : Theme.line
                            Text {
                                anchors.centerIn: parent
                                text: modelData.goal; color: parent.parent.earned ? Theme.gold : Theme.dim
                                font { family: Theme.fontFamily; pixelSize: modelData.goal >= 1000 ? 11 : 13; weight: Font.Bold }
                            }
                        }
                    }
                }
            }

            // The next one to earn, and how close you are
            readonly property var nextOne: {
                for (const a of Tracker.achievements) if (!a.earned) return a
                return null
            }
            Text {
                objectName: "nextBall"
                y: 372
                text: parent.nextOne ? "NEXT: " + parent.nextOne.title.toUpperCase() + "   " + parent.nextOne.progress + " / " + parent.nextOne.goal
                                     : "EVERY BALL EARNED!"
                color: parent.nextOne ? Theme.soft : Theme.gold
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1 }
            }
            Rectangle {
                y: 404; width: 768; height: 10; radius: 5
                color: Theme.panel
                Rectangle {
                    height: parent.height; radius: 5
                    width: parent.parent.nextOne ? parent.width * parent.parent.nextOne.progress / Math.max(1, parent.parent.nextOne.goal) : parent.width
                    color: card.outfitColor
                }
            }
        }
    }

    // ===================== THE TROPHY CASE =====================
    Item {
        visible: card.view === 1
        x: 40; y: 80; width: 1200; height: 624

        Text {
            objectName: "trophyEmpty"
            anchors.centerIn: parent
            visible: Tracker.shinyCount === 0
            horizontalAlignment: Text.AlignHCenter
            text: "No shinies yet\n\nAbout 1 day in 20 is one of your shiny days."
            color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.Bold }
        }

        GridView {
            id: trophies
            objectName: "trophyGrid"
            anchors.fill: parent
            activeFocusOnTab: count > 0
            readonly property bool highlighted: activeFocus && currentItem !== null
            cellWidth: 200; cellHeight: 220
            clip: true
            model: Tracker.shinies
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            Keys.onReturnPressed: card.goTo(currentIndex)
            Keys.onEnterPressed: card.goTo(currentIndex)

            delegate: Item {
                id: trophy
                width: 200; height: 220
                readonly property var brief: Dex.formBrief(modelData.key)
                readonly property string path: brief.pixel_s || brief.art_s || brief.pixel || ""
                Rectangle {
                    anchors.fill: parent; anchors.margins: 8
                    radius: 12
                    color: Theme.surface
                    border.width: trophies.activeFocus && trophies.currentIndex === index ? 3 : 1
                    border.color: trophies.activeFocus && trophies.currentIndex === index ? Theme.accent : Theme.line
                }
                Image {
                    x: (parent.width - width) / 2; y: 20
                    width: 120; height: 120
                    fillMode: Image.PreserveAspectFit
                    smooth: !trophy.path.startsWith("versions") && trophy.path.startsWith("other")
                    source: Pictures.revision >= 0 ? Pictures.url(trophy.path) : ""
                }
                Icon { x: 22; y: 20; width: 18; height: 18; name: "star"; color: Theme.gold }
                Text {
                    y: 146; width: parent.width; horizontalAlignment: Text.AlignHCenter
                    text: (trophy.brief.name || "").toUpperCase(); color: Theme.text; elide: Text.ElideRight
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.ExtraBold }
                }
                Text {
                    y: 172; width: parent.width; horizontalAlignment: Text.AlignHCenter
                    text: Qt.formatDate(modelData.date, "MMM d, yyyy"); color: Theme.gold
                    font { family: Theme.fontFamily; pixelSize: 15; weight: Font.Bold }
                }
                MouseArea { anchors.fill: parent; onClicked: card.goTo(index) }
            }
        }
    }

    // Enter on a trophy: go to that Pokemon
    function goTo(index) {
        const shiny = Tracker.shinies[index]
        if (!shiny) return
        Dex.goTo(shiny.species)
        close()
    }

    FileDialog {
        id: picker
        title: "Pick a picture for your trainer card"
        nameFilters: ["Pictures (*.png *.jpg *.jpeg)"]
        onAccepted: card.importError = Trainer.importSprite(selectedFile)
    }
}
