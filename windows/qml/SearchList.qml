// SearchList.qml - the list of every Pokemon, with a search box. It opens over the right side
// when you choose the name or just start typing. Up and Down pick, Enter goes there, Esc closes.
import QtQuick
import Pokedex

FocusScope {
    id: search
    objectName: "searchList"

    property bool shown: false
    readonly property string query: DexList.query
    readonly property int currentId: view.currentItem ? view.currentItem.pokemonId : 0
    signal closed()

    function open(text) {
        box.text = text
        DexList.query = text
        view.currentIndex = text === "" ? Dex.id - 1 : 0        // the one on screen, or the best match
        view.positionViewAtIndex(view.currentIndex, ListView.Center)
        shown = true
        box.forceActiveFocus()
    }
    function close() {
        shown = false
        closed()
    }
    function focusBox() { box.forceActiveFocus() }
    function go() {
        if (currentId) Dex.goTo(currentId)
        close()
    }

    visible: shown
    Rectangle { anchors.fill: parent; color: Theme.bg }

    // ===================== SEARCH BOX AND CLOSE =====================
    Rectangle {
        id: top
        width: parent.width; height: 120
        color: Theme.surface
        Rectangle {
            x: 12; y: 9; width: 348; height: 45; radius: 9
            color: Theme.bg
            border.width: 2; border.color: Theme.accent
            Icon { x: 12; y: 13; width: 20; height: 20; name: "search"; color: Theme.dim }
            TextInput {
                id: box
                x: 42; width: parent.width - 54; height: parent.height
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                selectionColor: Theme.accent
                maximumLength: 24
                activeFocusOnTab: true
                readonly property bool highlighted: activeFocus
                clip: true
                font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                onTextEdited: {
                    DexList.query = text
                    view.currentIndex = text === "" ? Dex.id - 1 : 0
                    view.positionViewAtIndex(view.currentIndex, text === "" ? ListView.Center : ListView.Beginning)
                }
                Text {
                    anchors.fill: parent
                    verticalAlignment: Text.AlignVCenter
                    visible: box.text === ""
                    text: "Name, number or type"
                    color: Theme.dim
                    font: box.font
                }
                Keys.onUpPressed: view.decrementCurrentIndex()
                Keys.onDownPressed: view.incrementCurrentIndex()
                Keys.onReturnPressed: search.go()
                Keys.onEnterPressed: search.go()
            }
        }
        PokeButton {
            objectName: "closeListButton"
            x: 369; y: 9; width: 195; height: 45
            text: "CLOSE"; icon: "close"
            onActivated: search.close()
        }

        // Generations, 1 to 9
        Text {
            x: 15; y: 66; height: 42
            verticalAlignment: Text.AlignVCenter
            text: "GEN"; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
        }
        Row {
            x: 66; y: 66; spacing: 4
            Repeater {
                model: 9
                FocusScope {
                    id: gen
                    objectName: "gen" + (index + 1)
                    width: 50; height: 42
                    activeFocusOnTab: true
                    signal activated()
                    onActivated: {
                        box.text = ""
                        DexList.query = ""
                        view.currentIndex = DexList.firstOfGeneration(index + 1)
                        view.positionViewAtIndex(view.currentIndex, ListView.Beginning)
                        box.forceActiveFocus()
                    }
                    readonly property bool active: search.query === "" && search.currentId > 0
                        && DexList.firstOfGeneration(index + 1) <= search.currentId - 1
                        && (index === 8 || DexList.firstOfGeneration(index + 2) > search.currentId - 1)
                    readonly property bool lit: activeFocus || genMouse.containsMouse
                    readonly property bool highlighted: activeFocus
                    Rectangle {
                        anchors.fill: parent; radius: 8
                        color: gen.active ? Theme.accent : Theme.panel
                        border.width: gen.activeFocus ? 2 : 1
                        border.color: gen.active || gen.lit ? Theme.accent : Theme.line
                    }
                    Text {
                        anchors.centerIn: parent
                        text: index + 1
                        color: gen.active ? Theme.text : Theme.soft
                        font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                    }
                    MouseArea { id: genMouse; anchors.fill: parent; hoverEnabled: true; onClicked: gen.activated() }
                    Keys.onReturnPressed: gen.activated()
                }
            }
        }
        Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }
    }

    // ===================== THE ROWS =====================
    ListView {
        id: view
        y: top.height; width: parent.width; height: parent.height - y
        clip: true
        model: DexList
        highlightMoveDuration: 0
        boundsBehavior: Flickable.StopAtBounds
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)

        delegate: Rectangle {
            id: row
            readonly property int pokemonId: model.id
            readonly property var types: model.types
            readonly property bool picked: ListView.isCurrentItem
            width: view.width; height: 72
            color: picked ? Theme.mix(Theme.bg, Theme.accent, 0.28)
                          : rowMouse.containsMouse ? Qt.lighter(index % 2 ? Theme.bg : Theme.surface, 1.4)
                          : index % 2 ? Theme.bg : Theme.surface
            Rectangle { width: 6; height: parent.height; color: Theme.typeColor(model.types[0]) }
            Image {
                x: 21; width: 66; height: 66
                anchors.verticalCenter: parent.verticalCenter
                fillMode: Image.PreserveAspectFit
                smooth: false
                source: Pictures.revision >= 0 ? Pictures.url(model.picture) : ""
            }
            Text {
                x: 102; y: 9; text: model.number; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
            }
            Text {
                x: 102; y: 33; width: 300; text: model.name; color: Theme.text; elide: Text.ElideRight
                font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
            }
            Column {
                anchors.right: parent.right; anchors.rightMargin: 18
                anchors.verticalCenter: parent.verticalCenter
                Repeater {
                    model: row.types.slice(0, 2)
                    Text {
                        anchors.right: parent.right
                        text: modelData.toUpperCase()
                        color: Qt.lighter(Theme.typeColor(modelData), 1.25)
                        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                    }
                }
            }
            MouseArea {
                id: rowMouse
                anchors.fill: parent
                hoverEnabled: true
                onClicked: { view.currentIndex = index; search.go() }
            }
        }
    }

    Column {
        objectName: "nothingFound"
        visible: view.count === 0
        anchors.centerIn: view
        spacing: 6
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Nothing found"; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Try part of a name, a number or a type"; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small }
        }
    }

    Keys.onEscapePressed: close()
}
