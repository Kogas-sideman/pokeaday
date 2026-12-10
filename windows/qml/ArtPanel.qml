// ArtPanel.qml - the big picture of the Pokemon, with its category and types under it.
// The art style (official art, pixel sprite or 3D) is chosen in the settings; SHINY is a quick switch here.
import QtQuick
import QtQuick.Shapes
import Pokedex

FocusScope {
    id: panel
    objectName: "artPanel"

    property bool shiny: false
    Component.onCompleted: shiny = Dex.shinyDay
    Connections { target: Dex; function onDayChanged() { panel.shiny = Dex.shinyDay } }

    readonly property var form: Dex.pokemon.forms[Dex.form]
    readonly property var pics: form ? form.pictures : ({})
    readonly property color typeColor: Theme.typeColor(form ? form.types[0] : "")

    // Pixel sprites move if they can and you want them to
    readonly property bool moving: Settings.artStyle === 1 && Settings.movingSprites && !!pics[shiny ? "anim_s" : "anim"]
    readonly property string picturePath: {
        const pick = (plain, sparkly) => (shiny && pics[sparkly]) ? pics[sparkly] : pics[plain]
        if (Settings.artStyle === 2) return pick("home", "home_s") || pick("art", "art_s") || ""
        if (Settings.artStyle === 1) return (moving ? pick("anim", "anim_s") : pick("pixel", "pixel_s")) || pick("art", "art_s") || ""
        return pick("art", "art_s") || ""
    }
    readonly property bool isPixelArt: picturePath !== "" && !picturePath.startsWith("other/")
    readonly property url source: Pictures.revision >= 0 ? Pictures.url(picturePath) : ""
    readonly property bool placeholderVisible: (moving ? animated.status : still.status) !== Image.Ready

    // ===================== THE PICTURE =====================

    Item {
        id: frame
        width: parent.width
        height: 419

        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.mix(Theme.bg, panel.typeColor, 0.16) }
                GradientStop { position: 1; color: Theme.bg }
            }
        }

        // Corner brackets, like a camera's viewfinder
        Repeater {
            model: [[0, 0, 1, 1], [1, 0, -1, 1], [0, 1, 1, -1], [1, 1, -1, -1]]
            Shape {
                readonly property real cornerX: modelData[0] ? frame.width - 24 : 24
                readonly property real cornerY: modelData[1] ? frame.height - 20 : 20
                ShapePath {
                    strokeWidth: 3
                    strokeColor: Qt.lighter(panel.typeColor, 1.2)
                    fillColor: "transparent"
                    startX: cornerX; startY: cornerY + modelData[3] * 34
                    PathLine { x: cornerX; y: cornerY }
                    PathLine { x: cornerX + modelData[2] * 34; y: cornerY }
                }
            }
        }

        Image {
            id: still
            visible: !panel.moving
            anchors.centerIn: parent
            source: panel.moving ? "" : panel.source
            smooth: !panel.isPixelArt
            mipmap: !panel.isPixelArt
            fillMode: Image.PreserveAspectFit
            // Pixel art only grows by whole numbers, so its pixels stay square
            readonly property real room: Math.min(frame.width - 120, frame.height - 60)
            readonly property real grow: panel.isPixelArt ? Math.max(1, Math.floor(room / Math.max(1, Math.max(implicitWidth, implicitHeight))))
                                                          : room / Math.max(1, Math.max(implicitWidth, implicitHeight))
            width: implicitWidth * grow
            height: implicitHeight * grow
        }
        AnimatedImage {
            id: animated
            visible: panel.moving
            playing: visible
            anchors.centerIn: parent
            source: panel.moving ? panel.source : ""
            smooth: false
            readonly property real grow: Math.max(1, Math.floor(Math.min(frame.width - 120, frame.height - 60) / Math.max(1, Math.max(implicitWidth, implicitHeight))))
            width: implicitWidth * grow
            height: implicitHeight * grow
        }

        // While the picture downloads: a faint Poke Ball
        Item {
            visible: panel.placeholderVisible
            anchors.centerIn: parent
            width: 120; height: 120
            opacity: 0.25
            Rectangle { anchors.fill: parent; radius: 60; color: "transparent"; border.width: 4; border.color: Theme.dim }
            Rectangle { width: parent.width; height: 4; anchors.centerIn: parent; color: Theme.dim }
            Rectangle { width: 34; height: 34; radius: 17; anchors.centerIn: parent; color: Theme.bg; border.width: 4; border.color: Theme.dim }
        }

        Sparkles { anchors.fill: parent; anchors.margins: 40; visible: panel.shiny }

        // A ribbon on today's Pokemon on a shiny day. A plain shape for now; real ribbons come later.
        Item {
            id: ribbon
            objectName: "ribbon"
            visible: Dex.shinyDay && Dex.id === Dex.todayId && Dex.form === Dex.todayForm
            x: 44; y: frame.height - 112
            width: 52; height: 84
            Shape {
                anchors.fill: parent
                // the two tails, with a notch cut in each end
                ShapePath {
                    strokeWidth: 0; strokeColor: "transparent"
                    fillColor: Theme.mix(Theme.gold, Theme.accent, 0.35)
                    startX: 14; startY: 30
                    PathLine { x: 4; y: 84 }
                    PathLine { x: 13; y: 76 }
                    PathLine { x: 22; y: 84 }
                    PathLine { x: 26; y: 34 }
                    PathLine { x: 30; y: 84 }
                    PathLine { x: 39; y: 76 }
                    PathLine { x: 48; y: 84 }
                    PathLine { x: 38; y: 30 }
                }
            }
            Rectangle {
                width: 52; height: 52; radius: 26
                color: Theme.gold
                border.width: 4; border.color: Theme.mix(Theme.gold, Theme.black, 0.3)
                Icon { anchors.centerIn: parent; width: 24; height: 24; name: "star"; color: Theme.black }
            }
        }

        // "LEGENDARY" or "MYTHICAL"
        Rectangle {
            visible: !!Dex.pokemon.rank
            x: 72; y: 25
            width: rankText.width + 22; height: 30; radius: 6
            color: Qt.rgba(0, 0, 0, 0.35)
            border.width: 2; border.color: Theme.gold
            Text {
                id: rankText
                anchors.centerIn: parent
                text: Dex.pokemon.rank ? Dex.pokemon.rank.toUpperCase() : ""
                color: Theme.gold
                font { family: Theme.fontFamily; pixelSize: 15; weight: Font.Bold; letterSpacing: 1.5 }
            }
        }

        // The SHINY switch
        FocusScope {
            id: shinySwitch
            objectName: "shinySwitch"
            anchors.right: parent.right; anchors.rightMargin: 72          // clear of the corner bracket
            y: 22; width: 132; height: 36
            activeFocusOnTab: true
            readonly property bool lit: activeFocus || shinyMouse.containsMouse
            readonly property bool highlighted: activeFocus
            Rectangle {
                anchors.fill: parent; radius: 18
                color: panel.shiny ? Theme.mix(Theme.panel, Theme.gold, 0.25) : Qt.rgba(0, 0, 0, 0.35)
                border.width: shinySwitch.activeFocus ? 2 : 1
                border.color: shinySwitch.activeFocus ? Theme.accent : panel.shiny ? Theme.gold : Theme.line
            }
            Row {
                anchors.centerIn: parent; spacing: 8
                Icon { width: 16; height: 16; name: "star"; color: panel.shiny ? Theme.gold : Theme.dim; anchors.verticalCenter: parent.verticalCenter }
                Text {
                    text: "SHINY"
                    color: panel.shiny ? Theme.gold : shinySwitch.lit ? Theme.text : Theme.dim
                    font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
                }
            }
            MouseArea { id: shinyMouse; anchors.fill: parent; hoverEnabled: true; onClicked: panel.shiny = !panel.shiny }
            Keys.onReturnPressed: panel.shiny = !panel.shiny
            Keys.onEnterPressed: panel.shiny = !panel.shiny
            Keys.onSpacePressed: panel.shiny = !panel.shiny
        }
    }

    // ===================== CATEGORY AND TYPES =====================

    Rectangle {
        y: frame.height; width: parent.width; height: parent.height - frame.height
        color: Theme.bg
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        Text {
            y: 14; width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: Dex.pokemon.genus || ""
            color: Theme.text
            font { family: Theme.fontFamily; pixelSize: Theme.body; weight: Font.DemiBold }
        }
        Row {
            y: 48
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            Repeater {
                objectName: "typeBadges"
                model: panel.form ? panel.form.types : []
                TypeBadge { type: modelData }
            }
        }
    }
}
