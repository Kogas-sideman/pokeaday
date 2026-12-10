// SettingsMenu.qml - every setting in one place. It covers the whole screen while it's open.
// Move around with the arrows, press Enter to choose, Esc to close.
import QtQuick
import Pokedex

FocusScope {
    id: menu
    objectName: "settingsMenu"

    property bool shown: false
    signal closed()
    signal trainerCardRequested()

    function open() {
        shown = true
        firstChoice.forceActiveFocus()
    }
    function close() {
        shown = false
        closed()
    }

    visible: shown
    Rectangle { anchors.fill: parent; color: Theme.bg }
    MouseArea { anchors.fill: parent }            // nothing underneath can be clicked while it's open

    Rectangle {
        width: parent.width; height: 56
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }
        Icon { x: 22; y: 15; width: 26; height: 26; name: "gear"; color: Theme.accent }
        Text {
            x: 62; height: 56; verticalAlignment: Text.AlignVCenter
            text: "SETTINGS"; color: Theme.accent
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 4.5 }
        }
        Text {
            objectName: "versionText"
            anchors.right: parent.right; anchors.rightMargin: 64
            height: 56; verticalAlignment: Text.AlignVCenter
            text: "VERSION " + Qt.application.version; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: 14; weight: Font.Bold; letterSpacing: 1.5 }
        }
        IconButton {
            objectName: "closeSettingsButton"
            anchors.right: parent.right; anchors.rightMargin: 8; y: 8
            icon: "close"
            onActivated: menu.close()
        }
    }

    // A heading on the left, its choices on the right
    component Setting: Item {
        property string title
        property string note
        default property alias choices: row.data
        width: menu.width - 64; height: Math.max(row.height, 48) + 22
        Text {
            y: 6; width: 300
            text: parent.title; color: Theme.dim
            font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 2 }
        }
        Text {
            y: 30; width: 290; visible: text !== ""
            text: parent.note; color: Theme.dim; wrapMode: Text.WordWrap
            font { family: Theme.fontFamily; pixelSize: 14 }
        }
        Flow { id: row; x: 310; width: parent.width - 310; spacing: 10 }
    }

    Column {
        x: 32; y: 80
        spacing: 8

        Setting {
            title: "REGION"
            note: "Pokédex entries from that region's games"
            OptionChip {
                id: firstChoice
                objectName: "region_All"
                text: "All"; chosen: Settings.region === ""
                onActivated: Settings.region = ""
            }
            Repeater {
                model: Settings.regions
                OptionChip {
                    objectName: "region_" + modelData
                    text: modelData; chosen: Settings.region === modelData
                    onActivated: Settings.region = modelData
                }
            }
        }
        Setting {
            title: "ART STYLE"
            Repeater {
                model: ["Official art", "Pixel sprites", "3D"]
                OptionChip {
                    objectName: "style_" + index
                    text: modelData; chosen: Settings.artStyle === index
                    onActivated: Settings.artStyle = index
                }
            }
        }
        Setting {
            title: "PIXEL SPRITES"
            OptionChip { objectName: "sprites_moving"; text: "Moving"; chosen: Settings.movingSprites; onActivated: Settings.movingSprites = true }
            OptionChip { objectName: "sprites_still"; text: "Still"; chosen: !Settings.movingSprites; onActivated: Settings.movingSprites = false }
        }
        Setting {
            title: "CRIES"
            OptionChip { objectName: "cries_on"; text: "On"; chosen: Settings.criesOn; onActivated: Settings.criesOn = true }
            OptionChip { objectName: "cries_off"; text: "Off"; chosen: !Settings.criesOn; onActivated: Settings.criesOn = false }
            OptionChip { objectName: "volumeDown"; text: "−"; width: 56; onActivated: Settings.cryVolume = Math.max(0, Settings.cryVolume - 0.1) }
            Text {
                width: 90; height: 48
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                text: Math.round(Settings.cryVolume * 100) + "%"; color: Theme.text
                font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
            }
            OptionChip { objectName: "volumeUp"; text: "+"; width: 56; onActivated: Settings.cryVolume = Math.min(1, Settings.cryVolume + 0.1) }
            OptionChip { objectName: "cryKind_new"; text: "New"; chosen: !Settings.oldCries; onActivated: Settings.oldCries = false }
            OptionChip { objectName: "cryKind_old"; text: "Game Boy"; chosen: Settings.oldCries; onActivated: Settings.oldCries = true }
        }
        Setting {
            title: "WINDOW"
            note: Settings.tv ? "On a TV it's always full screen" : ""
            Repeater {
                model: ["Windowed", "Borderless", "Fullscreen"]
                OptionChip {
                    objectName: "window_" + index
                    text: modelData; chosen: Settings.windowMode === index
                    onActivated: Settings.windowMode = index
                }
            }
        }
        Setting {
            title: "ALWAYS ON TOP"
            OptionChip { objectName: "onTop_on"; text: "On"; chosen: Settings.alwaysOnTop; onActivated: Settings.alwaysOnTop = true }
            OptionChip { objectName: "onTop_off"; text: "Off"; chosen: !Settings.alwaysOnTop; onActivated: Settings.alwaysOnTop = false }
        }
        Setting {
            title: "TRAINER CARD"
            note: "Your name, sprite and Poké Balls"
            OptionChip {
                objectName: "trainerCardButton"; text: "Open"
                onActivated: { menu.close(); menu.trainerCardRequested() }
            }
        }
    }

    Keys.onEscapePressed: close()
}
