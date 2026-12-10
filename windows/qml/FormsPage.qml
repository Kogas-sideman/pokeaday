// FormsPage.qml - every form, three to a row. Choosing one shows it, and you stay on this page.
import QtQuick
import Pokedex

FocusScope {
    id: page
    objectName: "formsPage"
    property bool shiny: false

    readonly property var forms: Dex.pokemon.forms || []

    function activate(index) { Dex.chooseForm(index) }

    Nothing { objectName: "noForms"; visible: page.forms.length < 2; text: "No other forms" }

    GridView {
        id: grid
        objectName: "formsGrid"
        activeFocusOnTab: true
        readonly property bool highlighted: activeFocus && currentItem !== null
        visible: page.forms.length >= 2
        anchors.fill: parent
        anchors.margins: 12
        cellWidth: width / 3
        cellHeight: 174
        clip: true
        focus: true
        model: page.forms.length >= 2 ? page.forms : []
        boundsBehavior: Flickable.StopAtBounds
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, GridView.Contain)
        Keys.onReturnPressed: page.activate(currentIndex)
        Keys.onEnterPressed: page.activate(currentIndex)

        delegate: Item {
            width: grid.cellWidth
            height: grid.cellHeight
            readonly property bool chosen: index === Dex.form
            readonly property bool lit: mouse.containsMouse || (grid.activeFocus && GridView.isCurrentItem)
            readonly property color typeColor: Theme.typeColor(modelData.types.length ? modelData.types[0] : "")

            Rectangle {
                anchors.fill: parent
                anchors.margins: 4
                radius: 10
                color: Theme.mix(Theme.panel, parent.typeColor, parent.chosen ? 0.26 : parent.lit ? 0.2 : 0.12)
                border.width: parent.chosen || (grid.activeFocus && parent.GridView.isCurrentItem) ? 2 : 1
                border.color: parent.chosen || parent.lit ? Theme.accent : Theme.line

                Text {
                    id: label
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 8
                    x: 6; width: parent.width - 12
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData.label
                    color: parent.parent.chosen ? Theme.text : Theme.soft
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    font { family: Theme.fontFamily; pixelSize: 16; weight: Font.Bold }
                }
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 8
                    height: label.y - 14; width: parent.width - 16
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    source: Pictures.revision >= 0
                            ? Pictures.url(page.shiny && modelData.pictures.art_s ? modelData.pictures.art_s : modelData.pictures.art) : ""
                }
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                onClicked: { grid.currentIndex = index; page.activate(index) }
            }
        }
    }
}
