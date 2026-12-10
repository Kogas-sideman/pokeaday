// Reveal.qml - the rare-day reveal. The first time you see your Pokemon on one of your shiny days,
// the screen dims, stars twinkle, "A RARE ENCOUNTER!" comes up, then your shiny Pokemon.
// Any key or click closes it, or it closes by itself after a few seconds.
import QtQuick
import Pokedex

FocusScope {
    id: reveal
    objectName: "reveal"

    property bool shown: false
    signal closed()

    readonly property var form: Dex.id === Dex.todayId ? Dex.pokemon.forms[Dex.todayForm] : undefined
    readonly property string picturePath: form ? (form.pictures.art_s || form.pictures.art || "") : ""

    function open() {
        if (shown) return
        shown = true
        reveal.forceActiveFocus()
        intro.restart()
        autoClose.restart()
    }

    function close() {
        if (!shown) return
        shown = false
        autoClose.stop()
        Dex.revealSeen()
        closed()
    }

    opacity: shown ? 1 : 0
    visible: shown || opacity > 0
    Behavior on opacity { NumberAnimation { duration: 300 } }

    Timer { id: autoClose; interval: 6000; onTriggered: reveal.close() }

    Keys.onPressed: (event) => {
        reveal.close()
        event.accepted = true
    }
    MouseArea { anchors.fill: parent; enabled: reveal.shown; onClicked: reveal.close() }

    Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.93 }

    Sparkles {
        width: 640; height: 460
        anchors.centerIn: parent
        visible: reveal.visible
    }

    Text {
        id: title
        objectName: "revealTitle"
        y: 120
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: "A RARE ENCOUNTER!"
        color: Theme.gold
        font { family: Theme.fontFamily; pixelSize: 44; weight: Font.ExtraBold; letterSpacing: 4 }
    }

    Image {
        id: picture
        anchors.horizontalCenter: parent.horizontalCenter
        y: 200
        width: 320; height: 320
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
        source: Pictures.revision >= 0 ? Pictures.url(reveal.picturePath) : ""
    }

    Text {
        id: name
        y: 548
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: Dex.id === Dex.todayId ? "SHINY " + (Dex.pokemon.name || "").toUpperCase() : ""
        color: Theme.text
        font { family: Theme.fontFamily; pixelSize: Theme.medium; weight: Font.ExtraBold; letterSpacing: 2 }
    }

    Text {
        y: 650
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: "Press any key"
        color: Theme.dim
        font { family: Theme.fontFamily; pixelSize: Theme.small; weight: Font.Bold; letterSpacing: 1.5 }
    }

    // The title first, then the Pokemon pops in, then its name
    SequentialAnimation {
        id: intro
        PropertyAction { targets: [title, name]; property: "opacity"; value: 0 }
        PropertyAction { target: picture; property: "opacity"; value: 0 }
        PropertyAction { target: picture; property: "scale"; value: 0.3 }
        PauseAnimation { duration: 250 }
        NumberAnimation { target: title; property: "opacity"; to: 1; duration: 450 }
        PauseAnimation { duration: 500 }
        ParallelAnimation {
            NumberAnimation { target: picture; property: "opacity"; to: 1; duration: 350 }
            NumberAnimation { target: picture; property: "scale"; to: 1; duration: 550; easing.type: Easing.OutBack }
        }
        NumberAnimation { target: name; property: "opacity"; to: 1; duration: 350 }
    }
}
