// BiomePage.qml - one habitat, like a page in a museum: its painted scene, every Pokemon that lives
// there (the ones you've had are ticked), and all 17 biomes to jump to. Choosing a Pokemon goes to it,
// so you can wander from one to the next. Opened from LIVES IN on the DEX page, or the leaf at the top.
import QtQuick
import Pokedex

FocusScope {
    id: page
    objectName: "biomePage"

    property bool shown: false
    property string biome: "grassland"
    signal closed()

    readonly property var members: shown ? Dex.livesIn(biome) : []
    readonly property int seenCount: { Tracker.seenCount; return members.filter(p => Tracker.seen(p.id)).length }
    readonly property string name: (Dex.biomes.find(b => b.id === biome) || { name: "" }).name

    function open(id) {
        biome = id
        shown = true
        grid.currentIndex = 0
        grid.positionViewAtBeginning()
        grid.forceActiveFocus()
    }
    function close() {
        shown = false
        closed()
    }
    // Goes to a Pokemon (and its form) and closes the page
    function choose(index) {
        const p = members[index]
        if (!p) return
        Dex.goTo(p.id)
        const form = Dex.pokemon.forms.findIndex(f => f.key === p.key)
        if (form > 0) Dex.chooseForm(form)
        close()
    }

    visible: shown
    Rectangle { anchors.fill: parent; color: Theme.bg }
    MouseArea { anchors.fill: parent; onWheel: (wheel) => wheel.accepted = true }   // nothing underneath

    // ===================== TOP =====================
    Rectangle {
        width: parent.width; height: 56
        color: Theme.surface
        Icon { x: 22; y: 15; width: 26; height: 26; name: "leaf"; color: Theme.accent }
        Text {
            x: 62; height: 56; verticalAlignment: Text.AlignVCenter
            text: "HABITATS"; color: Theme.accent
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 4.5 }
        }
        IconButton {
            objectName: "closeBiomeButton"
            anchors.right: parent.right; anchors.rightMargin: 8; y: 8
            icon: "close"
            onActivated: page.close()
        }
    }

    // ===================== THE SCENE =====================
    BiomeScene {
        y: 56; width: parent.width; height: 196
        biome: page.biome
    }
    Rectangle {                                     // so the words stay readable over any scene
        y: 172; width: parent.width; height: 80
        gradient: Gradient {
            GradientStop { position: 0; color: "transparent" }
            GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.72) }
        }
    }
    Text {
        objectName: "biomeName"
        x: 32; y: 190
        text: page.name.toUpperCase(); color: Theme.text
        font { family: Theme.fontFamily; pixelSize: Theme.large; weight: Font.ExtraBold; letterSpacing: 2 }
    }
    Text {
        objectName: "biomeCount"
        anchors.right: parent.right; anchors.rightMargin: 32; y: 202
        text: page.members.length + " Pokémon live here · you've seen " + page.seenCount
        color: Theme.soft
        font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.Bold }
    }

    // ===================== EVERY BIOME =====================
    Grid {
        id: chips
        x: 16; y: 262
        // Two rows, however many biomes there are
        columns: Math.ceil(Dex.biomes.length / 2); columnSpacing: 4; rowSpacing: 8
        // From the stage's fixed 1280 width, so the chips are in place from the first frame
        readonly property real chipWidth: Math.floor((1280 - 32 - (columns - 1) * columnSpacing) / columns)
        Repeater {
            model: Dex.biomes
            OptionChip {
                objectName: "biomeChip_" + modelData.id
                width: chips.chipWidth; height: 40
                text: modelData.name
                chosen: page.biome === modelData.id
                onActivated: page.open(modelData.id)
            }
        }
    }

    // ===================== WHO LIVES HERE =====================
    GridView {
        id: grid
        objectName: "biomeGrid"
        x: 16; y: 362; width: parent.width - 32; height: parent.height - y - 8
        readonly property int columns: Math.max(1, Math.floor(width / cellWidth))
        cellWidth: 156; cellHeight: 116
        clip: true
        activeFocusOnTab: count > 0
        readonly property bool highlighted: activeFocus && currentItem !== null
        highlightMoveDuration: 0
        cacheBuffer: 0                              // only the rows on screen load their pictures
        boundsBehavior: Flickable.StopAtBounds
        model: page.members
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, GridView.Contain)
        Keys.onReturnPressed: page.choose(currentIndex)
        Keys.onEnterPressed: page.choose(currentIndex)
        Keys.onSpacePressed: page.choose(currentIndex)
        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Home) { currentIndex = 0; event.accepted = true }
            else if (event.key === Qt.Key_End) { currentIndex = count - 1; event.accepted = true }
        }

        delegate: Item {
            id: cell
            width: grid.cellWidth; height: grid.cellHeight
            readonly property bool seen: { Tracker.seenCount; return Tracker.seen(modelData.id) }
            readonly property var brief: Dex.formBrief(modelData.key)
            readonly property bool current: GridView.isCurrentItem && grid.activeFocus

            Rectangle {
                anchors.fill: parent; anchors.margins: 4
                radius: 10
                color: mouse.containsMouse ? Theme.mix(Theme.panel, Theme.accent, 0.1) : Theme.panel
                border.width: cell.current ? 3 : 1
                border.color: cell.current ? Theme.text : Theme.line
            }
            Image {
                x: (parent.width - width) / 2; y: 6
                width: 64; height: 64
                fillMode: Image.PreserveAspectFit
                smooth: false
                asynchronous: true
                source: Pictures.revision >= 0 ? Pictures.url(cell.brief.pixel || cell.brief.art || "") : ""
            }
            Text {
                visible: cell.seen
                x: parent.width - 30; y: 8
                text: "✓"; color: Theme.gold
                font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.ExtraBold }
            }
            Text {
                x: 6; y: 72; width: parent.width - 12
                horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
                text: modelData.name; color: Theme.text
                font { family: Theme.fontFamily; pixelSize: 15; weight: Font.Bold }
            }
            Text {
                x: 6; y: 92; width: parent.width - 12
                horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
                text: modelData.label ? modelData.label.replace(" Form", "") : "#" + String(modelData.id).padStart(4, "0")
                color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: 13; weight: Font.Bold }
            }
            MouseArea {
                id: mouse
                anchors.fill: parent; hoverEnabled: true
                onClicked: page.choose(index)
            }
        }
    }
}
