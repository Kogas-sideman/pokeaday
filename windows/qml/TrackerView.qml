// TrackerView.qml - every Pokemon you've had as your daily Pokemon, out of all 1,025.
// Seen ones show their sprite. The arrow keys move around; Enter on a seen one goes there.
import QtQuick
import Pokedex

FocusScope {
    id: tracker
    objectName: "trackerView"

    property bool shown: false
    signal closed()

    function open() {
        shown = true
        grid.currentIndex = Dex.id - 1
        grid.positionViewAtIndex(grid.currentIndex, GridView.Center)
        grid.forceActiveFocus()
    }
    function close() {
        shown = false
        closed()
    }
    function focusGrid() { grid.forceActiveFocus() }
    function go(id) {
        if (!Tracker.seen(id)) return
        Dex.goTo(id)
        close()
    }

    visible: shown
    Rectangle { anchors.fill: parent; color: Theme.bg }
    MouseArea { anchors.fill: parent }            // nothing underneath can be clicked while it's open

    // ===================== TOP =====================
    Rectangle {
        id: top
        width: parent.width; height: 56
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }
        Rectangle { x: 24; y: 21; width: 14; height: 14; radius: 7; color: "#358AC4" }
        Text {
            x: 50; height: 56; verticalAlignment: Text.AlignVCenter
            text: "DEX TRACKER"; color: Theme.accent
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 4.5 }
        }
        Text {
            objectName: "trackerCount"
            anchors.right: closeButton.left; anchors.rightMargin: 18
            height: 56; verticalAlignment: Text.AlignVCenter
            text: Tracker.seenCount + " / 1025"; color: Theme.soft
            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
        }
        IconButton {
            id: closeButton
            anchors.right: parent.right; anchors.rightMargin: 8; y: 8
            icon: "close"
            onActivated: tracker.close()
        }
    }

    // ===================== THE GRID =====================
    GridView {
        id: grid
        objectName: "trackerGrid"
        activeFocusOnTab: true
        readonly property bool highlighted: activeFocus && currentItem !== null
        x: 16; y: top.height + 8
        width: parent.width - 32; height: parent.height - y - 60
        cellWidth: width / 16; cellHeight: cellWidth
        clip: true
        model: 1025
        highlightMoveDuration: 0
        boundsBehavior: Flickable.StopAtBounds
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, GridView.Contain)
        Keys.onReturnPressed: tracker.go(currentIndex + 1)
        Keys.onEnterPressed: tracker.go(currentIndex + 1)

        delegate: Item {
            id: cell
            width: grid.cellWidth; height: grid.cellHeight
            readonly property int pokemonId: index + 1
            readonly property bool seen: Tracker.seenCount >= 0 && Tracker.seen(pokemonId)      // re-checked when the list changes
            readonly property string picturePath: seen ? Dex.brief(pokemonId).pixel : ""
            readonly property bool picked: GridView.isCurrentItem && grid.activeFocus

            Rectangle {
                anchors.fill: parent; anchors.margins: 4; radius: 8
                color: cell.seen ? Theme.mix(Theme.panel, Theme.accent, 0.12) : Theme.panel
                border.width: cell.picked ? 3 : 1
                border.color: cell.picked ? Theme.accent : cell.seen ? Theme.mix(Theme.line, Theme.accent, 0.5) : Theme.line
            }
            Text {
                visible: !cell.seen
                anchors.centerIn: parent
                text: cell.pokemonId; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: 15; weight: Font.Bold }
            }
            Image {
                visible: cell.seen
                anchors.fill: parent; anchors.margins: 8
                fillMode: Image.PreserveAspectFit
                smooth: false
                source: cell.seen && Pictures.revision >= 0 ? Pictures.url(cell.picturePath) : ""
            }
            MouseArea { anchors.fill: parent; onClicked: { grid.currentIndex = index; tracker.go(cell.pokemonId) } }
        }
    }

    // ===================== BOTTOM =====================
    Text {
        x: 24; y: parent.height - 44
        text: "DAILY POKÉMON ONLY"; color: Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2.25 }
    }
    Rectangle {                                      // how far you've got
        x: 330; y: parent.height - 36; width: parent.width - 360; height: 10; radius: 5
        color: Theme.panel
        Rectangle { width: parent.width * Tracker.seenCount / 1025; height: parent.height; radius: 5; color: Theme.accent }
    }

    Keys.onEscapePressed: close()
}
