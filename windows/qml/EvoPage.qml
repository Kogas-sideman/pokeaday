// EvoPage.qml - the evolution family, one card each. Choosing one goes to that Pokemon.
import QtQuick
import Pokedex

FocusScope {
    id: page
    objectName: "evoPage"
    property bool shiny: false

    readonly property var family: Dex.pokemon.evolutions || []
    readonly property int count: family.length
    readonly property real cardHeight: count <= 4 ? 147 : 117         // longer families get smaller cards

    function activate(index) {
        const e = family[index]
        if (e && e.id !== Dex.id) Dex.goTo(e.id)
    }

    Nothing { objectName: "noEvolutions"; visible: page.count < 2; text: "Does not evolve" }

    ListView {
        id: list
        objectName: "evoList"
        activeFocusOnTab: true
        readonly property bool highlighted: activeFocus && currentItem !== null
        visible: page.count >= 2
        anchors.fill: parent
        anchors.margins: 12
        spacing: 9
        clip: true
        focus: true
        model: page.count >= 2 ? page.family : []
        boundsBehavior: Flickable.StopAtBounds
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
        Keys.onReturnPressed: page.activate(currentIndex)
        Keys.onEnterPressed: page.activate(currentIndex)

        delegate: Rectangle {
            id: card
            width: list.width
            height: page.cardHeight
            readonly property var info: Dex.brief(modelData.id)
            readonly property bool isCurrent: modelData.id === Dex.id
            readonly property bool lit: mouse.containsMouse || (list.activeFocus && ListView.isCurrentItem)
            readonly property color typeColor: Theme.typeColor(info.types ? info.types[0] : "")
            radius: 10
            color: Theme.mix(Theme.panel, typeColor, isCurrent ? 0.24 : lit ? 0.16 : 0.07)
            border.width: isCurrent || (list.activeFocus && ListView.isCurrentItem) ? 2 : 1
            border.color: isCurrent || lit ? Theme.accent : Theme.line

            Image {
                x: 15; y: 8
                width: card.height - 16; height: width
                fillMode: Image.PreserveAspectFit
                mipmap: true
                source: Pictures.revision >= 0 ? Pictures.url(page.shiny && card.info.art_s ? card.info.art_s : card.info.art) : ""
            }
            Column {
                x: card.height + 21
                width: card.width - x - 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Text {
                    width: parent.width
                    text: modelData.name.toUpperCase()
                    color: Theme.text
                    elide: Text.ElideRight
                    font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
                }
                Text {
                    width: parent.width
                    text: modelData.from === 0 ? "First stage" : modelData.how
                    color: modelData.from === 0 ? Theme.dim : Theme.gold
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                }
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                onClicked: { list.currentIndex = index; page.activate(index) }
            }
        }
    }
}
