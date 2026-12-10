// MorePage.qml - the TRAINERS who use it, and its first ANIME appearances
import QtQuick
import Pokedex

FocusScope {
    id: page
    objectName: "morePage"
    property bool shiny: false
    property alias view: tabs.current

    SubTabs { id: tabs; width: parent.width; labels: ["TRAINERS", "ANIME"]; namePrefix: "moreTab" }

    Item {
        id: area
        y: tabs.height; width: parent.width; height: parent.height - y

        // ===================== TRAINERS =====================
        Nothing { objectName: "noTrainers"; visible: page.view === 0 && (Dex.pokemon.trainers || []).length === 0; text: "None on file" }
        ListView {
            objectName: "trainerList"
            activeFocusOnTab: true                  // so long lists can be scrolled with the keys
            highlightMoveDuration: 0
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
            readonly property bool highlighted: activeFocus && currentItem !== null
            visible: page.view === 0 && count > 0
            anchors.fill: parent; anchors.margins: 12
            spacing: 9; clip: true
            model: Dex.pokemon.trainers || []
            boundsBehavior: Flickable.StopAtBounds
            delegate: Panel {
                width: ListView.view.width; height: 69
                border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 2 : 1
                border.color: ListView.isCurrentItem && ListView.view.activeFocus ? Theme.accent : Theme.line
                Rectangle {
                    x: 15; anchors.verticalCenter: parent.verticalCenter
                    width: 45; height: 45; radius: 22.5
                    color: Theme.mix(Theme.panel, Theme.typeColor(Dex.pokemon.forms[0].types[0]), 0.6)
                    Text {
                        anchors.centerIn: parent
                        text: modelData.name.charAt(0); color: Theme.text
                        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
                    }
                }
                Text {
                    x: 75; y: 9; text: modelData.name; color: Theme.text
                    font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold }
                }
                Text {
                    objectName: "trainerRole" + index
                    x: 75; y: 39; width: tag.x - x - 10; elide: Text.ElideRight
                    // the region first, unless the role already says it
                    text: (modelData.region && modelData.role.indexOf(modelData.region) < 0 ? modelData.region + " · " : "")
                          + modelData.role
                    color: Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                }
                // From the games or the anime
                Rectangle {
                    id: tag
                    anchors.right: parent.right; anchors.rightMargin: 15; anchors.verticalCenter: parent.verticalCenter
                    width: tagText.contentWidth + 20; height: 28; radius: 14
                    readonly property bool anime: modelData.source === "Anime"
                    color: "transparent"
                    border.width: 2; border.color: anime ? "#B07CE0" : Theme.person
                    Text {
                        id: tagText
                        objectName: "trainerTag" + index
                        anchors.centerIn: parent
                        text: parent.anime ? "ANIME" : "GAME"; color: parent.border.color
                        font { family: Theme.fontFamily; pixelSize: 14; weight: Font.Bold; letterSpacing: 1.5 }
                    }
                }
            }
        }

        // ===================== ANIME =====================
        Column {
            objectName: "noAnime"
            visible: page.view === 1 && (Dex.pokemon.debuts || []).length === 0
            anchors.centerIn: parent
            spacing: 6
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Not in the anime yet"; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "as of December 2026"; color: Theme.dim
                font { family: Theme.fontFamily; pixelSize: Theme.small }
            }
        }
        ListView {
            objectName: "animeList"
            activeFocusOnTab: true                  // so long lists can be scrolled with the keys
            highlightMoveDuration: 0
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
            readonly property bool highlighted: activeFocus && currentItem !== null
            visible: page.view === 1 && count > 0
            anchors.fill: parent; anchors.margins: 12
            spacing: 9; clip: true
            model: Dex.pokemon.debuts || []
            boundsBehavior: Flickable.StopAtBounds
            delegate: Panel {
                id: debut
                width: ListView.view.width
                height: title.y + title.height + 42
                border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 2 : 1
                border.color: ListView.isCurrentItem && ListView.view.activeFocus ? Theme.accent : Theme.line
                readonly property bool isForm: modelData.form !== ""
                Rectangle { width: 6; height: parent.height; radius: 3; color: debut.isForm ? Theme.gold : Theme.accent }
                Text {
                    x: 24; y: 9; width: parent.width - 42
                    text: debut.isForm ? Dex.pokemon.name + " (" + modelData.form + ")"
                                       : index === 0 ? "FIRST APPEARANCE" : "FIRST IN THE MAIN SHOW"
                    color: debut.isForm ? Theme.gold : Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: debut.isForm ? 0 : 1.5 }
                }
                Text {
                    id: title
                    x: 24; y: 36; width: parent.width - 42
                    text: modelData.title; color: Theme.text
                    wrapMode: Text.WordWrap
                    font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
                }
                Text {
                    x: 24; y: title.y + title.height + 6; width: parent.width - 42
                    text: modelData.where; color: Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold }
                }
            }
        }
    }
}
